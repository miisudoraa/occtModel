#include "baseWingTest.h"
#include <cmath>
#include "Cylinder.h"
BaseWing::BaseWing(PartType type = Wing0):partType(type)
{
	initParams();
}

BaseWing::~BaseWing()
{
}

/*
* @brief 初始化构造器参数
* @param
* @return
*/
void BaseWing::initParams()
{
	//翼截面使用
	builderInfos["RChord"] = ParaInfo("RChord", 500, "mm");//根弦长
	builderInfos["RMaxThickLen"] = ParaInfo("RMaxThickLen", 0.6, "");//根最大厚度位置
	builderInfos["RRethick"] = ParaInfo("RRethick", 0.04, "");//根相对厚度
	builderInfos["Span"] = ParaInfo("Span", 500, "mm");//展长
	builderInfos["TChord"] = ParaInfo("TChord", 100, "mm");//梢弦长
	builderInfos["TMaxThickLen"] = ParaInfo("TMaxThickLen", 0.5, "");//梢最大厚度位置
	builderInfos["TRethick"] = ParaInfo("TRethick", 0.04, "");//梢相对厚度
	builderInfos["SweepBackAngle"] = ParaInfo("SweepBackAngle", 60, "DEG");//前缘后掠角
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
	builderInfos["XPoints"] = lengInfo;//翼横截面长度点集
	builderInfos["YPoints"] = thickInfo;//翼横截面高度点集
	//翼根弦点集使用
	builderInfos["RootCurvePointSet"] = ParaInfo("RootCurvePointSet", 0, "");//翼根弦点集
	//舵轴使用
	builderInfos["ShaftPos"] = ParaInfo("ShaftPos", 0, "mm");//旋转轴绝对位置
	builderInfos["ShaftDiameter"] = ParaInfo("ShaftDiameter", 0, "mm");//旋转轴直径
	builderInfos["ShaftLength"] = ParaInfo("ShaftLength", 0, "mm");//旋转轴长度
	//翼面形状使用
	builderInfos["LeadingEdgeCharmferAngle"] = ParaInfo("LeadingEdgeCharmferAngle", 0, "DEG");//前缘倒角角度
	builderInfos["LeadingEdgeWidthRatio"] = ParaInfo("LeadingEdgeWidthRatio", 0, "");//前缘倒角宽度比例
}

/*
* @brief 按类型进行参数差异化设计
* @param
* @return 参数表
*/
void BaseWing::ParamsByType(PartType type)
{
	//有些翼型存在无用参数，根据翼型归零或固定
	switch (type)
	{	
	case Wing0:
	{
		ParaInfo lengInfo;
		lengInfo.name = "XPoints";
		lengInfo.PointSet = {};
		lengInfo.unit = "";
		builderInfos["XPoints"] = lengInfo;//翼横截面长度点集
		ParaInfo thickInfo;
		thickInfo.name = "YPoints";
		thickInfo.PointSet = {};
		thickInfo.unit = "";
		builderInfos["YPoints"] = thickInfo;//翼横截面高度点集
		break;
	}
	case Wing1:
	{
		ParaInfo lengInfo;
		lengInfo.name = "XPoints";
		lengInfo.PointSet = {};
		lengInfo.unit = "";
		builderInfos["XPoints"] = lengInfo;//翼横截面长度点集
		ParaInfo thickInfo;
		thickInfo.name = "YPoints";
		thickInfo.PointSet = {};
		thickInfo.unit = "";
		builderInfos["YPoints"] = thickInfo;//翼横截面高度点集
		break;
	}
	case Wing2:
	{
		builderInfos["RMaxThickLen"] = ParaInfo("RMaxThickLen", 0.5, "");
		builderInfos["TMaxThickLen"] = ParaInfo("TMaxThickLen", 0.5, "");
		ParaInfo lengInfo;
		lengInfo.name = "XPoints";
		lengInfo.PointSet = {};
		lengInfo.unit = "";
		builderInfos["XPoints"] = lengInfo;//翼横截面长度点集
		ParaInfo thickInfo;
		thickInfo.name = "YPoints";
		thickInfo.PointSet = {};
		thickInfo.unit = "";
		builderInfos["YPoints"] = thickInfo;//翼横截面高度点集
		break;
	}
	case Custom_Wing:
	{
		builderInfos["RMaxThickLen"] = ParaInfo("RMaxThickLen", 0, "");//根最大厚度位置
		builderInfos["RRethick"] = ParaInfo("RRethick", 0, "");//根相对厚度
		builderInfos["TMaxThickLen"] = ParaInfo("TMaxThickLen", 0, "");//梢最大厚度位置
		builderInfos["TRethick"] = ParaInfo("TRethick", 0, "");//梢相对厚度
		break;
	}
	default:
		break;
	}
}

bool BaseWing::Build()
{
	m_shape.clear();
	ParamsByType(partType);
	const bool hasSHaft = builderInfos["ShaftPos"].value != 0 && builderInfos["ShaftDiameter"].value != 0 && builderInfos["ShaftLength"].value != 0;
	const bool hasMiddle = builderInfos["LeadingEdgeCharmferAngle"].value != 0 && builderInfos["LeadingEdgeWidthRatio"].value != 0;
	TopoDS_Wire bottomWire;
	TopoDS_Wire rootExtWire;
	TopoDS_Wire middleWire;
	TopoDS_Wire topWire;
	if (partType == Wing0 || partType == Wing1 || partType == Wing2)
	{
		// === 底面截面 ===
		bottomWire = BuildSectionWire(builderInfos["RChord"].value, builderInfos["RMaxThickLen"].value, builderInfos["RRethick"].value, 0.0, 0.0);
		//获取中间截面起点x轴位置
		double middleStartX;//中间截面x偏移
		double middleY = builderInfos["LeadingEdgeWidthRatio"].value * builderInfos["Span"].value;//中间截面高度偏移
		if (builderInfos["LeadingEdgeCharmferAngle"].value != 0)
		{
			middleStartX = -(builderInfos["LeadingEdgeWidthRatio"].value * builderInfos["Span"].value) / std::tan(builderInfos["LeadingEdgeCharmferAngle"].value * M_PI / 180.0);
		}
		else
		{
			middleStartX = 0;
		}
		//顶面偏移计算（后掠 + Span）
		double sweepRad = builderInfos["SweepBackAngle"].value * M_PI / 180.0;
		double dx = middleStartX + (builderInfos["Span"].value - middleY) * std::tan(sweepRad);//顶面x偏移
		double dz = builderInfos["Span"].value;//顶面高度偏移
		double tChordEnd = dx + builderInfos["TChord"].value;//获取翼梢尾部位置
		double rChordEnd = builderInfos["RChord"].value;//获取翼根尾部位置
		double tanEndEdge = builderInfos["Span"].value / (tChordEnd - rChordEnd);//翼面尾沿斜率
		double middleEndX = (middleY + tanEndEdge * rChordEnd) / tanEndEdge; //y-y0 = k(x-x0) y0 = 0 x0 = builderInfos[0].value
		// === 中间截面 ===
		middleWire = BuildSectionWire(middleEndX - middleStartX, builderInfos["RMaxThickLen"].value, builderInfos["RRethick"].value, middleStartX, middleY);
		// === 顶面截面 ===
		topWire = BuildSectionWire(builderInfos["TChord"].value, builderInfos["TMaxThickLen"].value, builderInfos["TRethick"].value, dx, dz);
		// === 气动网格偏移底面截面
		rootExtWire = BuildSectionWire(builderInfos["RChord"].value, builderInfos["RMaxThickLen"].value, builderInfos["RRethick"].value, 0.0, -meshAllowance);
	}
	else if (partType == Custom_Wing)
	{

		// === 底面截面 ===
		TopoDS_Wire bottomWire = BuildSectionWire(builderInfos["XPoints"].PointSet, builderInfos["YPoints"].PointSet, builderInfos["RChord"].value, 0, 0);
		//获取中间截面起点x轴位置
		double middleStartX;//中间截面x偏移
		double middleY = builderInfos["LeadingEdgeWidthRatio"].value * builderInfos["Span"].value;//中间截面高度偏移
		if (builderInfos["LeadingEdgeCharmferAngle"].value != 0)
		{
			middleStartX = -(builderInfos["LeadingEdgeWidthRatio"].value * builderInfos["Span"].value) / std::tan(builderInfos["LeadingEdgeCharmferAngle"].value * M_PI / 180.0);
		}
		else
		{
			middleStartX = 0;
		}
		//顶面偏移计算（后掠 + Span）
		double sweepRad = builderInfos["SweepBackAngle"].value * M_PI / 180.0;
		double dx = middleStartX + (builderInfos["Span"].value - middleY) * std::tan(sweepRad);//顶面x偏移
		double dz = builderInfos["Span"].value;//顶面高度偏移
		double tChordEnd = dx + builderInfos["TChord"].value;//获取翼梢尾部位置
		double rChordEnd = builderInfos["RChord"].value;//获取翼根尾部位置
		double tanEndEdge = builderInfos["Span"].value / (tChordEnd - rChordEnd);//翼面尾沿斜率
		double middleEndX = (middleY + tanEndEdge * rChordEnd) / tanEndEdge; //y-y0 = k(x-x0) y0 = 0 x0 = builderInfos[0].value
		// === 中间截面 ===
		TopoDS_Wire middleWire = BuildSectionWire(builderInfos["XPoints"].PointSet, builderInfos["YPoints"].PointSet, middleEndX - middleStartX, middleStartX, middleY);
		// === 顶面截面 ===
		TopoDS_Wire topWire = BuildSectionWire(builderInfos["XPoints"].PointSet, builderInfos["YPoints"].PointSet, builderInfos["TChord"].value, dx, dz);
		// === 气动网格偏移底面截面
		TopoDS_Wire rootExtWire = BuildSectionWire(builderInfos["XPoints"].PointSet, builderInfos["YPoints"].PointSet, builderInfos["RChord"].value, 0, -meshAllowance);
		TopoDS_Shape buildShape;
	}
	TopoDS_Shape buildShape;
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
	if (hasSHaft)//只要一个为0，则不会存在旋转轴
	{
		gp_Trsf wingTrsf;
		wingTrsf.SetTranslation(gp_Vec(0, 0, builderInfos["ShaftLength"].value));
		buildShape = BRepBuilderAPI_Transform(buildShape, wingTrsf).Shape();
		//创建舵轴
		Cylinder rudder;
		rudder.SetParams({ {"Width",builderInfos["ShaftDiameter"].value,"mm"},{"Length",builderInfos["ShaftLength"].value + meshAllowance,"mm"},{"Height",builderInfos["ShaftDiameter"].value,"mm"} });
		rudder.Build();
		TopoDS_Shape rudderShape = rudder.Shape().value("Cylinder");
		gp_Trsf rudderTrsf;
		rudderTrsf.SetTranslationPart(gp_Vec(builderInfos["ShaftPos"].value - meshAllowance / 2, 0, 0));
		rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderTrsf);
		gp_Trsf rudderRot;
		rudderRot.SetRotation(gp_Ax1(gp_Pnt(builderInfos["ShaftPos"].value, 0, 0), gp_Dir(0, 1, 0)), -M_PI / 2.0);
		rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderRot).Shape();
		BRepAlgoAPI_Fuse fuse(buildShape, rudderShape);
		if (!fuse.IsDone())
			return false;
		m_shape.insert(QStringLiteral("实体"), fuse.Shape());
	}
	else
		m_shape.insert(QStringLiteral("实体"), buildShape);

}


/*
* @brief 规则形状截面线框构建
* @param
* @return
*/
TopoDS_Wire BaseWing::BuildSectionWire(double chord, double maxThickLen, double thickRatio, double xOffset, double zOffset) const
{
	double MaxThickChord = chord * maxThickLen;
	double height = chord * thickRatio * 0.5;
	std::vector<gp_Pnt> CrossPoints;
	switch (partType)
	{
	case Wing0: //5点：钝尾缘
		CrossPoints.push_back(gp_Pnt(xOffset, 0, zOffset));
		CrossPoints.push_back(gp_Pnt(xOffset + chord - MaxThickChord, height, zOffset));
		CrossPoints.push_back(gp_Pnt(xOffset + chord, height, zOffset));
		break;
	case Wing1: //6点：尖尾，上下各一个折点
	{
		double offsetX1 = (chord - chord * maxThickLen) * 0.5;
		double offsetX2 = offsetX1 + chord * maxThickLen;
		CrossPoints.push_back(gp_Pnt(xOffset, 0.0, zOffset));
		CrossPoints.push_back(gp_Pnt(xOffset + offsetX1, height, zOffset));
		CrossPoints.push_back(gp_Pnt(xOffset + offsetX2, height, zOffset));
		CrossPoints.push_back(gp_Pnt(xOffset + chord, 0.0, zOffset));
		break;
	}

	case Wing2: //4点：菱形，最大厚度固定在50%弦长
		CrossPoints.push_back(gp_Pnt(xOffset, 0, zOffset));
		CrossPoints.push_back(gp_Pnt(xOffset + chord - MaxThickChord, height, zOffset));
		CrossPoints.push_back(gp_Pnt(xOffset + chord, 0.0, zOffset));
		break;

	default:  
		break;
	}
	// 上表面正序 + 倒序镜像下半部：跳过中线上的点（前缘、尖尾缘）
	std::vector<gp_Pnt> loopPoints = CrossPoints;
	for (int i = static_cast<int>(CrossPoints.size()) - 1; i >= 1; --i)
	{
		const gp_Pnt& p = CrossPoints[i];
		if (std::abs(p.Y()) < 1e-9)
			continue;
		loopPoints.push_back(gp_Pnt(p.X(), -p.Y(), p.Z()));
	}

	BRepBuilderAPI_MakeWire wire;
	if (loopPoints.size() < 3)
		return TopoDS_Wire();

	for (size_t i = 0; i < loopPoints.size(); ++i)
		wire.Add(BRepBuilderAPI_MakeEdge(loopPoints[i], loopPoints[(i + 1) % loopPoints.size()]));
	return wire.Wire();
}
/*
* @brief 曲线形状截面线框构建
* @param
* @return
*/
TopoDS_Wire BaseWing::BuildSectionWire(QVector<double> X, QVector<double> Y, double chord, double dx, double dz) const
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

/*
* @brief 设置part类型
* @param type part类型
* @return
*/
void BaseWing::setPartType(PartType type)
{
	this->partType = type;
}
/*
* @brief 返回part类型
* @param 
* @return part类型
*/
int BaseWing::BuilderType() const
{
	return partType;
}

/*
* @brief 返回shape容器
* @param
* @return shape容器
*/
const QMap<QString, TopoDS_Shape>& BaseWing::Shape() const
{
	return m_shape;
}

/*
* @brief 设置构造参数
* @param params 参数表
* @return
*/
void BaseWing::SetParams(std::map<std::string, ParaInfo> params)
{
	this->builderInfos = params;
}

/*
* @brief 返回构造参数
* @param
* @return 参数表
*/
const std::map<std::string, ParaInfo>& BaseWing::Params() const
{
	return builderInfos;
}

/*
* @brief 设置几何模型类型
* @param isSolid true 实体 false 壳体
* @return
*/
void BaseWing::setSolid(bool isSolid)
{
	//只有翼面固定是实体
	this->isSolid = true;
}
/*
* @brief 返回几何模型类型
* @param
* @return true 实体 false 壳体
*/
bool BaseWing::getSolid() const
{
	return this->isSolid;
}