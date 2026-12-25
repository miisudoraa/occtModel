#include "BaseWing0.h"
#include "Cylinder.h"
#include <ShapeFix_Shell.hxx>
#include <BRepBuilderAPI_Sewing.hxx>
#include <TopoDS.hxx>
#include "baseWingTest.h"
BaseWing0::BaseWing0()
{
	builderInfos.push_back({ "RChord",500,"mm" });
	builderInfos.push_back({ "RMaxThickLen",0.6,"" });
	builderInfos.push_back({ "RRethick",0.04,"" });
	builderInfos.push_back({ "Span",500,"mm" });
	builderInfos.push_back({ "TChord",100,"mm" });
	builderInfos.push_back({ "TMaxThickLen",0.5,"" });
	builderInfos.push_back({ "TRethick",0.04,"" });
	builderInfos.push_back({ "SweepBackAngle",60,"DEG" });
	builderInfos.push_back({ "ShaftPos", 0, "mm" });//旋转轴信息，默认无旋转轴添加
	builderInfos.push_back({ "ShaftDiameter", 0, "mm" });
	builderInfos.push_back({ "ShaftLength", 0, "mm" });
	builderInfos.push_back({ "LeadingEdgeCharmferAngle", 0, "DEG" });
	builderInfos.push_back({ "LeadingEdgeWidthRatio", 0, "" });
}

BaseWing0::~BaseWing0()
{
}



bool BaseWing0::Build()
{
	m_shape.clear();
	const bool hasSHaft = builderInfos[8].value != 0 && builderInfos[9].value != 0 && builderInfos[10].value != 0;
	const bool hasMiddle = builderInfos[11].value != 0 && builderInfos[12].value != 0;

	// === 底面截面 ===
	TopoDS_Wire bottomWire = BuildSectionWire(builderInfos[0].value, builderInfos[1].value, builderInfos[2].value, 0.0, 0.0);
	//获取中间截面起点x轴位置
	double middleStartX;//中间截面x偏移
	double middleY = builderInfos[12].value * builderInfos[3].value;//中间截面高度偏移
	if (builderInfos[11].value != 0)
	{
		middleStartX = - (builderInfos[12].value * builderInfos[3].value) / std::tan(builderInfos[11].value * M_PI / 180.0);
	}
	else
	{
		middleStartX = 0;
	}
	//顶面偏移计算（后掠 + Span）
	double sweepRad = builderInfos[7].value * M_PI / 180.0;
	double dx = middleStartX+(builderInfos[3].value- middleY) * std::tan(sweepRad);//顶面x偏移
	double dz = builderInfos[3].value;//顶面高度偏移
	double tChordEnd = dx + builderInfos[4].value;//获取翼梢尾部位置
	double rChordEnd = builderInfos[0].value;//获取翼梢尾部位置
	double tanEndEdge = builderInfos[3].value / (tChordEnd - rChordEnd);//翼面尾沿斜率
	double middleEndX = (middleY + tanEndEdge * rChordEnd) / tanEndEdge; //y-y0 = k(x-x0) y0 = 0 x0 = builderInfos[0].value
	// === 中间截面 ===
	TopoDS_Wire middleWire = BuildSectionWire(middleEndX - middleStartX, builderInfos[1].value, builderInfos[2].value, middleStartX, middleY);
	// === 顶面截面 ===
	TopoDS_Wire topWire = BuildSectionWire(builderInfos[4].value, builderInfos[5].value, builderInfos[6].value, dx, dz);
	// === 气动网格偏移底面截面
	TopoDS_Wire rootExtWire = BuildSectionWire(builderInfos[0].value, builderInfos[1].value, builderInfos[2].value, 0.0, - meshAllowance);

	TopoDS_Shape buildShape;
	if (isSolid)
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
		wingTrsf.SetTranslation(gp_Vec(0, 0, builderInfos[10].value));
		buildShape = BRepBuilderAPI_Transform(buildShape, wingTrsf).Shape();
		if (hasSHaft)//只要一个为0，则不会存在旋转轴
		{
			//创建舵轴
			Cylinder rudder;
			rudder.SetParams({ {"Width",builderInfos[9].value,"mm"},{"Length",builderInfos[10].value+meshAllowance,"mm"},{"Height",builderInfos[9].value,"mm"} });
			rudder.Build();
			TopoDS_Shape rudderShape = rudder.Shape().value("Cylinder");
			gp_Trsf rudderTrsf;
			rudderTrsf.SetTranslationPart(gp_Vec(builderInfos[8].value - meshAllowance/2, 0, 0));
			rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderTrsf);
			gp_Trsf rudderRot;
			rudderRot.SetRotation(gp_Ax1(gp_Pnt(builderInfos[8].value, 0, 0), gp_Dir(0, 1, 0)), -M_PI / 2.0);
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
		wingTrsf.SetTranslation(gp_Vec(0, 0, builderInfos[10].value));
		buildShape = BRepBuilderAPI_Transform(buildShape, wingTrsf).Shape();
		if (hasSHaft)//只要一个为0，则不会存在旋转轴
		{
			//创建舵轴
			Cylinder rudder;
			rudder.SetParams({ {"Width",builderInfos[9].value,"mm"},{"Length",builderInfos[10].value + meshAllowance,"mm"},{"Height",builderInfos[9].value,"mm"} });
			rudder.Build();
			TopoDS_Shape rudderShape = rudder.Shape().value("Cylinder");
			gp_Trsf rudderTrsf;
			rudderTrsf.SetTranslationPart(gp_Vec(builderInfos[8].value - meshAllowance, 0, 0));
			rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderTrsf);
			gp_Trsf rudderRot;
			rudderRot.SetRotation(gp_Ax1(gp_Pnt(builderInfos[8].value, 0, 0), gp_Dir(0, 1, 0)), -M_PI / 2.0);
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

int BaseWing0::BuilderType() const
{
	return 0x201;
}

const QMap<QString, TopoDS_Shape>& BaseWing0::Shape() const
{
	return m_shape;
}

void BaseWing0::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& BaseWing0::Params() const
{
	return builderInfos;
}
void BaseWing0::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool BaseWing0::getSolid() const
{
	return this->isSolid;
}
TopoDS_Wire BaseWing0::BuildSectionWire(double chord, double maxThickLen, double thickRatio, double xOffset, double zOffset) const
{
	double MaxThickChord = chord * maxThickLen;
	double height = chord * thickRatio * 0.5;
	gp_Pnt p1(xOffset, 0, zOffset);
	gp_Pnt p2(xOffset + chord - MaxThickChord, height, zOffset);
	gp_Pnt p3(xOffset + chord, height, zOffset);
	gp_Pnt p4(xOffset + chord, -height, zOffset);
	gp_Pnt p5(xOffset + chord - MaxThickChord, -height, zOffset);
	BRepBuilderAPI_MakeWire wire;
	wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
	wire.Add(BRepBuilderAPI_MakeEdge(p2, p3));
	wire.Add(BRepBuilderAPI_MakeEdge(p3, p4));
	wire.Add(BRepBuilderAPI_MakeEdge(p4, p5));
	wire.Add(BRepBuilderAPI_MakeEdge(p5, p1));
	return wire;
}

