#include "CustomWing.h"
#include <GeomAPI_PointsToBSpline.hxx>
#include <Geom_BSplineCurve.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <TColgp_Array1OfPnt.hxx>
#include "Cylinder.h"
CustomWing::CustomWing()
{
	builderInfos.push_back({ "RChord",500,"mm" });
	builderInfos.push_back({ "RMaxThickLen",0.6,"" });
	builderInfos.push_back({ "RRethick",0.04,"" });
	builderInfos.push_back({ "Span",500,"mm" });
	builderInfos.push_back({ "TChord",100,"mm" });
	builderInfos.push_back({ "TMaxThickLen",0.5,"" });
	builderInfos.push_back({ "TRethick",0.04,"" });
	builderInfos.push_back({ "SweepBackAngle",60,"DEG" });
	ParaInfo lengInfo;
	lengInfo.name = "XPoints";
	lengInfo.PointSet = {
		1.0000, 0.9500, 0.9000, 0.8000, 0.7000, 0.6000, 0.5000, 0.4000, 0.3000,
		0.2500, 0.2000, 0.1500, 0.1000, 0.0750, 0.0500, 0.0250, 0.0125, 0.0000,
		0.0125, 0.0250, 0.0500, 0.0750, 0.1000, 0.1500, 0.2000, 0.2500, 0.3000,
		0.4000, 0.5000, 0.6000, 0.7000, 0.8000, 0.9000, 0.9500, 1.0000
	};
	ParaInfo thickInfo;
	thickInfo.name = "YPoints";
	thickInfo.PointSet = {
		0.00084, 0.00537, 0.00965, 0.01749, 0.02443, 0.03043, 0.03529, 0.03869,
		0.04001, 0.03961, 0.03825, 0.03564, 0.03121, 0.02800, 0.02369, 0.01743,
		0.01263, 0.00000, -0.01263, -0.01743, -0.02369, -0.02800, -0.03121,
		-0.03564, -0.03825, -0.03961, -0.04001, -0.03869, -0.03529, -0.03043,
		-0.02443, -0.01749, -0.00965, -0.00537, -0.00084
	};
	builderInfos.push_back(lengInfo);
	builderInfos.push_back(thickInfo);
	builderInfos.push_back({ "ShaftPos", 0, "mm" });//旋转轴信息，默认无旋转轴添加
	builderInfos.push_back({ "ShaftDiameter", 0, "mm" });
	builderInfos.push_back({ "ShaftLength", 0, "mm" });
	builderInfos.push_back({ "LeadingEdgeCharmferAngle", 0, "DEG" });
	builderInfos.push_back({ "LeadingEdgeWidthRatio", 0, "" });
}

CustomWing::~CustomWing()
{
}
bool CustomWing::Build()
{
	m_shape.clear();

	const bool hasSHaft = builderInfos[10].value != 0 && builderInfos[11].value != 0 && builderInfos[12].value != 0;
	const bool hasMiddle = builderInfos[13].value != 0 && builderInfos[14].value != 0;
	// === 底面截面 ===
	TopoDS_Wire bottomWire = BuildSectionWire(builderInfos[8].PointSet, builderInfos[9].PointSet, builderInfos[0].value, 0, 0);
	//获取中间截面起点x轴位置
	double middleStartX;//中间截面x偏移
	double middleY = builderInfos[14].value * builderInfos[3].value;//中间截面高度偏移
	if (builderInfos[13].value != 0)
	{
		middleStartX = -(builderInfos[14].value * builderInfos[3].value) / std::tan(builderInfos[13].value * M_PI / 180.0);
	}
	else
	{
		middleStartX = 0;
	}
	//顶面偏移计算（后掠 + Span）
	double sweepRad = builderInfos[7].value * M_PI / 180.0;
	double dx = middleStartX + (builderInfos[3].value - middleY) * std::tan(sweepRad);//顶面x偏移
	double dz = builderInfos[3].value;//顶面高度偏移
	double tChordEnd = dx + builderInfos[4].value;//获取翼梢尾部位置
	double rChordEnd = builderInfos[0].value;//获取翼根尾部位置
	double tanEndEdge = builderInfos[3].value / (tChordEnd - rChordEnd);//翼面尾沿斜率
	double middleEndX = (middleY + tanEndEdge * rChordEnd) / tanEndEdge; //y-y0 = k(x-x0) y0 = 0 x0 = builderInfos[0].value
	// === 中间截面 ===
	TopoDS_Wire middleWire = BuildSectionWire(builderInfos[8].PointSet, builderInfos[9].PointSet, middleEndX - middleStartX, middleStartX, middleY);
	// === 顶面截面 ===
	TopoDS_Wire topWire = BuildSectionWire(builderInfos[8].PointSet, builderInfos[9].PointSet, builderInfos[4].value, dx, dz);
	// === 气动网格偏移底面截面
	TopoDS_Wire rootExtWire = BuildSectionWire(builderInfos[8].PointSet, builderInfos[9].PointSet, builderInfos[0].value, 0, -meshAllowance);
	TopoDS_Shape buildShape;
	if (isSolid)
	{
		BRepOffsetAPI_ThruSections loft(Standard_True, Standard_True, 1.0e-6);
		if (hasSHaft)
			loft.AddWire(bottomWire);
		else
			loft.AddWire(rootExtWire);
		if(hasMiddle)
			loft.AddWire(middleWire);
		loft.AddWire(topWire);
		loft.Build();
		if (!loft.IsDone())
			return false;
		buildShape = loft.Shape();
		gp_Trsf wingTrsf;
		wingTrsf.SetTranslation(gp_Vec(0, 0, builderInfos[12].value));
		buildShape = BRepBuilderAPI_Transform(buildShape, wingTrsf).Shape();
		if (hasSHaft)//只要一个为0，则不会存在旋转轴
		{
			//创建舵轴
			Cylinder rudder;
			rudder.SetParams({ {"Width",builderInfos[11].value,"mm"},{"Length",builderInfos[12].value + meshAllowance,"mm"},{"Height",builderInfos[11].value,"mm"} });
			rudder.Build();
			TopoDS_Shape rudderShape = rudder.Shape().value("Cylinder");
			gp_Trsf rudderTrsf;
			rudderTrsf.SetTranslationPart(gp_Vec(builderInfos[10].value - meshAllowance, 0, 0));
			rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderTrsf);
			gp_Trsf rudderRot;
			rudderRot.SetRotation(gp_Ax1(gp_Pnt(builderInfos[10].value, 0, 0), gp_Dir(0, 1, 0)), -M_PI / 2.0);
			rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderRot).Shape();
			BRepAlgoAPI_Fuse fuse(buildShape, rudderShape);
			if (!fuse.IsDone())
				return false;
			m_shape.insert(QStringLiteral("实体"), fuse.Shape());
		}
		else
			m_shape.insert(QStringLiteral("实体"), buildShape);
	}
	else
	{
		BRepOffsetAPI_ThruSections loft(Standard_True, Standard_True, 1.0e-6);
		if (hasSHaft)
			loft.AddWire(bottomWire);
		else
			loft.AddWire(rootExtWire);
		if (hasMiddle)
			loft.AddWire(middleWire);
		loft.AddWire(topWire);
		loft.Build();
		if (!loft.IsDone())
			return false;
		buildShape = loft.Shape();
		gp_Trsf wingTrsf;
		wingTrsf.SetTranslation(gp_Vec(0, 0, builderInfos[12].value));
		buildShape = BRepBuilderAPI_Transform(buildShape, wingTrsf).Shape();
		if (hasSHaft)//只要一个为0，则不会存在旋转轴
		{
			//创建舵轴
			Cylinder rudder;
			rudder.SetParams({ {"Width",builderInfos[11].value,"mm"},{"Length",builderInfos[12].value + meshAllowance,"mm"},{"Height",builderInfos[11].value,"mm"} });
			rudder.Build();
			TopoDS_Shape rudderShape = rudder.Shape().value("Cylinder");
			gp_Trsf rudderTrsf;
			rudderTrsf.SetTranslationPart(gp_Vec(builderInfos[10].value - meshAllowance, 0, 0));
			rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderTrsf);
			gp_Trsf rudderRot;
			rudderRot.SetRotation(gp_Ax1(gp_Pnt(builderInfos[10].value, 0, 0), gp_Dir(0, 1, 0)), -M_PI / 2.0);
			rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderRot).Shape();
			BRepAlgoAPI_Fuse fuse(buildShape, rudderShape);
			if (!fuse.IsDone())
				return false;
			m_shape.insert(QStringLiteral("壳体"), fuse.Shape());
		}
		else
			m_shape.insert(QStringLiteral("壳体"), buildShape);
	}


	return true;
}

int CustomWing::BuilderType() const
{
	return 0x204;
}

const QMap<QString, TopoDS_Shape>& CustomWing::Shape() const
{
	return m_shape;
}

void CustomWing::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& CustomWing::Params() const
{
	return builderInfos;
}

void CustomWing::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool CustomWing::getSolid() const
{
	return this->isSolid;
}

TopoDS_Wire CustomWing::BuildSectionWire(QVector<double> X, QVector<double> Y, double chord, double dx, double dz) const
{
	if (X.size() != Y.size() || X.size() < 4)
		return TopoDS_Wire();
	// 归一化坐标 -> 实际坐标
	std::vector<gp_Pnt> points;
	points.reserve(X.size());

	for (size_t i = 0; i < X.size(); ++i)
	{
		points.emplace_back(X[i] * chord + dx, Y[i] * chord, dz);
	}
	const int leIndex = X.size() / 2;
	//上表面
	TColgp_Array1OfPnt upper(1, leIndex + 1);
	for (int i = 0; i <= leIndex; ++i)
	{
		upper.SetValue(i + 1, points[i]);
	}
	GeomAPI_PointsToBSpline upperFit(upper, 3, 8, GeomAbs_C2, 1.0e-6);
	if (!upperFit.IsDone())
		return TopoDS_Wire();

	TopoDS_Edge upperEdge = BRepBuilderAPI_MakeEdge(upperFit.Curve());
	//下表面
	TColgp_Array1OfPnt lower(1, X.size() - leIndex);
	for (int i = leIndex; i < X.size(); ++i)
	{
		lower.SetValue(i - leIndex + 1, points[i]);
	}
	GeomAPI_PointsToBSpline lowerFit(lower, 3, 8, GeomAbs_C2, 1.0e-6);
	if (!lowerFit.IsDone())
		return TopoDS_Wire();

	TopoDS_Edge lowerEdge = BRepBuilderAPI_MakeEdge(lowerFit.Curve());
	
	BRepBuilderAPI_MakeWire wire;

	wire.Add(upperEdge);
	wire.Add(lowerEdge);
	if (!points.back().IsEqual(points.front(), Precision::Confusion()))
	{
		TopoDS_Edge trailingEdge = BRepBuilderAPI_MakeEdge(points.back(), points.front());
		wire.Add(trailingEdge);
	}
		
	

	if (!wire.IsDone())
		return TopoDS_Wire();

	return wire.Wire();
}


