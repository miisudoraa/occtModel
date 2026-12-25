#include "baseWingTest.h"
#include <cmath>
#include "Cylinder.h"
#include <Bnd_Box.hxx>
#include <BRepBndLib.hxx>
#include <GeomAPI_Interpolate.hxx>
#include "BRepPrimAPI_MakePrism.hxx"
#include <TopoDS.hxx>
#include "BRepBuilderAPI_MakePolygon.hxx"

BaseWing::BaseWing(PartType type):partType(type)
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
	ParaInfo rootCurveXInfo;
	rootCurveXInfo.name = "RootCurveXPoints";
	rootCurveXInfo.PointSet = {};
	rootCurveXInfo.unit = "mm";
	builderInfos["RootCurveXPoints"] = rootCurveXInfo;//翼根弦点集
	ParaInfo rootCurveZInfo;
	rootCurveZInfo.name = "RootCurveZPoints";
	rootCurveZInfo.PointSet = {};
	rootCurveZInfo.unit = "mm";
	builderInfos["RootCurveZPoints"] = rootCurveZInfo;//翼根弦点集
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
	const bool hasShaft = builderInfos["ShaftPos"].value != 0 && builderInfos["ShaftDiameter"].value != 0 && builderInfos["ShaftLength"].value != 0;
	const bool hasMiddle = builderInfos["LeadingEdgeCharmferAngle"].value != 0 && builderInfos["LeadingEdgeWidthRatio"].value != 0;
	const bool hasCut = builderInfos["RootCurveXPoints"].PointSet.size() != 0 && builderInfos["RootCurveZPoints"].PointSet.size() != 0;
	TopoDS_Wire bottomWire;//翼根线框
	TopoDS_Wire rootExtWire;//翼根线框偏移
	TopoDS_Wire middleWire;//中间截面线框
	TopoDS_Wire topWire;//翼梢线框
	double middleStartX=0;//中间截面x偏移
	double middleY=0;//中间截面y偏移
	double sweepRad;//顶面偏移计算（后掠 + Span）
	double dx;//顶面x偏移
	double dz;//顶面高度偏移
	double tChordEnd;//翼梢后缘位置
	double rChordEnd;//获取翼根后缘位置
	double tanEndEdge;//翼面尾缘斜率
	double middleEndX; //截面尾缘位置 y-y0 = k(x-x0) y0 = 0 x0 = builderInfos[0].value

	//后掠角度转弧度
	sweepRad = builderInfos["SweepBackAngle"].value * M_PI / 180.0;
	//判断是否可以绘制中间截面
	if (builderInfos["LeadingEdgeCharmferAngle"].value != 0 && builderInfos["LeadingEdgeWidthRatio"].value)
	{
		//中间截面高度偏移
		middleY = builderInfos["LeadingEdgeWidthRatio"].value * builderInfos["Span"].value;
		//获取中间截面起点x轴位置
		middleStartX = -(builderInfos["LeadingEdgeWidthRatio"].value * builderInfos["Span"].value) / std::tan(builderInfos["LeadingEdgeCharmferAngle"].value * M_PI / 180.0);
	}
	else
	{
		//无中间截面时，起点位置为0
		middleStartX = 0;
	}
	//翼梢面X轴偏移 = 中间截面起点X轴位置 + (展长 - 中间截面高度偏移) * tan(后掠角度)
	dx = middleStartX + (builderInfos["Span"].value - middleY) * std::tan(sweepRad);
	//翼梢面Z轴偏移 = 展长
	dz = builderInfos["Span"].value;
	//获取翼梢尾部位置 = 顶面x偏移 + 梢弦长
	tChordEnd = dx + builderInfos["TChord"].value;
	//获取翼根尾部位置 = 根弦长
	rChordEnd = builderInfos["RChord"].value;
	//翼面尾沿斜率 = 展长 / (翼梢尾部位置 - 翼根尾部位置)
	tanEndEdge = builderInfos["Span"].value / (tChordEnd - rChordEnd);
	//中间截面尾缘位置 = (中间截面高度偏移 + 翼面尾沿斜率 * 翼根尾部位置) / 翼面尾沿斜率
	middleEndX = (middleY + tanEndEdge * rChordEnd) / tanEndEdge; //y-y0 = k(x-x0) y0 = 0 x0 = builderInfos[0].value

	//根据不同类型的翼型，构建不同的截面线框
	if (partType == Wing0 || partType == Wing1 || partType == Wing2)
	{
		// === 底面截面 ===
		bottomWire = BuildSectionWire(builderInfos["RChord"].value, builderInfos["RMaxThickLen"].value, builderInfos["RRethick"].value, 0.0, 0.0);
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
		bottomWire = BuildSectionWire(builderInfos["XPoints"].PointSet, builderInfos["YPoints"].PointSet, builderInfos["RChord"].value, 0, 0);
		// === 中间截面 ===
		middleWire = BuildSectionWire(builderInfos["XPoints"].PointSet, builderInfos["YPoints"].PointSet, middleEndX - middleStartX, middleStartX, middleY);
		// === 顶面截面 ===
		topWire = BuildSectionWire(builderInfos["XPoints"].PointSet, builderInfos["YPoints"].PointSet, builderInfos["TChord"].value, dx, dz);
		// === 气动网格偏移底面截面
		rootExtWire = BuildSectionWire(builderInfos["XPoints"].PointSet, builderInfos["YPoints"].PointSet, builderInfos["RChord"].value, 0, -meshAllowance);
	}
	//翼面形状
	TopoDS_Shape wingShape;
	//放样生成实体
	BRepOffsetAPI_ThruSections loft(Standard_True, Standard_True, 1.0e-6);
	if (hasShaft)
		loft.AddWire(bottomWire);
	else
		loft.AddWire(rootExtWire);
	if (hasMiddle)
		loft.AddWire(middleWire);
	loft.AddWire(topWire);
	loft.Build();
	if (!loft.IsDone())
		return false;
	wingShape = loft.Shape();

	//翼面特殊设计
	if (hasShaft)//添加舵轴
	{
		wingShape = addRotateShaft(wingShape);
	}
	else if(hasCut)//翼面切除
	{
		wingShape = wingCut(wingShape, bottomWire);
	}
		
	m_shape.insert(QStringLiteral("实体"), wingShape);
	return true;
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

TopoDS_Shape BaseWing::shapeForCut(const double chord, const TopoDS_Wire& rootChordWire,
	QVector<double> X, QVector<double> Z)
{
	if (X.size() != Z.size() || X.size() < 2 || chord <= 0.0)
		return TopoDS_Shape();

	//X超出弦长直接放弃
	for (int i = 0; i < X.size(); i++)
	{
		if (X[i] < -1.0e-9 || X[i] > chord + 1.0e-9)
			return TopoDS_Shape();
	}

	//根弦包围盒：Y向给翼型厚度，用来决定刀具沿Y的穿透范围
	Bnd_Box box;
	BRepBndLib::Add(rootChordWire, box);
	if (box.IsVoid())
		return TopoDS_Shape();
	Standard_Real xMin, yMin, zMin, xMax, yMax, zMax;
	box.Get(xMin, yMin, zMin, xMax, yMax, zMax);
	const double thickness = yMax - yMin;    //翼型厚度
	if (thickness <= 0.0)
		return TopoDS_Shape();

	//曲线建在XZ平面：X弦向、Z展向
	const Standard_Integer n = (Standard_Integer)X.size();

	Handle(TColgp_HArray1OfPnt) pts = new TColgp_HArray1OfPnt(1, n);
	for (Standard_Integer i = 1; i <= n; ++i)
		pts->SetValue(i, gp_Pnt(X[i - 1], 0.0, Z[i - 1]));

	TColgp_Array1OfVec               tangents(1, n);
	Handle(TColStd_HArray1OfBoolean) tangFlags = new TColStd_HArray1OfBoolean(1, n);
	for (Standard_Integer i = 1; i <= n; ++i)
		tangFlags->SetValue(i, Standard_False);          // 其余点仍自动求切矢

	tangents.SetValue(1, gp_Vec(1.0, 0.0, 0.0));  tangFlags->SetValue(1, Standard_True);
	tangents.SetValue(2, gp_Vec(1.0, 0.0, 0.0));  tangFlags->SetValue(2, Standard_True);

	GeomAPI_Interpolate interpolate(pts, Standard_False, 1.0e-6);
	interpolate.Load(tangents, tangFlags, Standard_True);   // 第 2 个参数是 Handle
	interpolate.Perform();
	if (!interpolate.IsDone())
		return TopoDS_Shape();


	//曲线 + 首尾直线（弦线）围成闭合轮廓
	BRepBuilderAPI_MakeWire profile;
	profile.Add(BRepBuilderAPI_MakeEdge(interpolate.Curve()));

	const gp_Pnt pFirst = pts->Value(1);                       //(0, 0, z起点)
	const gp_Pnt pLast = pts->Value(pts->Length());            //(x终点, 0, z终点)
	const gp_Pnt pLastOnAxis(pLast.X(), 0.0, 0.0);
	const gp_Pnt pFirstOnAxis(pFirst.X(), 0.0, 0.0);

	if (!pLast.IsEqual(pLastOnAxis, Precision::Confusion()))
		profile.Add(BRepBuilderAPI_MakeEdge(pLast, pLastOnAxis));
	profile.Add(BRepBuilderAPI_MakeEdge(pLastOnAxis, pFirstOnAxis));
	if (!pFirst.IsEqual(pFirstOnAxis, Precision::Confusion()))
		profile.Add(BRepBuilderAPI_MakeEdge(pFirstOnAxis, pFirst));

	if (!profile.IsDone())
		return TopoDS_Shape();

	BRepBuilderAPI_MakeFace face(profile.Wire());
	if (!face.IsDone())
		return TopoDS_Shape();

	//沿-Y贯穿整个厚度，两侧各留一个厚度的余量，避免与翼面共面
	const double margin = thickness;
	gp_Trsf shift;
	shift.SetTranslation(gp_Vec(0.0, yMax + margin, 0.0));
	TopoDS_Face toolFace = TopoDS::Face(BRepBuilderAPI_Transform(face.Face(), shift, Standard_True).Shape());

	BRepPrimAPI_MakePrism prism(toolFace, gp_Vec(0.0, -(thickness + 2.0 * margin), 0.0));
	if (!prism.IsDone())
		return TopoDS_Shape();
	return prism.Shape();      // ← 实体刀具
}

TopoDS_Shape BaseWing::addRotateShaft(TopoDS_Shape& wingShape)
{
	gp_Trsf wingTrsf;
	wingTrsf.SetTranslation(gp_Vec(0, 0, builderInfos["ShaftLength"].value));
	wingShape = BRepBuilderAPI_Transform(wingShape, wingTrsf).Shape();
	//创建舵轴
	Cylinder rudder;
	rudder.SetParams({ {"Width", ParaInfo("Width", builderInfos["ShaftDiameter"].value, "mm")}, {"Length", ParaInfo("Length", builderInfos["ShaftLength"].value + meshAllowance, "mm")}, {"Height", ParaInfo("Height", builderInfos["ShaftDiameter"].value, "mm")} });
	rudder.Build();
	TopoDS_Shape rudderShape = rudder.Shape().value("Cylinder");
	gp_Trsf rudderTrsf;
	rudderTrsf.SetTranslationPart(gp_Vec(builderInfos["ShaftPos"].value - meshAllowance / 2, 0, 0));
	rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderTrsf);
	gp_Trsf rudderRot;
	rudderRot.SetRotation(gp_Ax1(gp_Pnt(builderInfos["ShaftPos"].value, 0, 0), gp_Dir(0, 1, 0)), -M_PI / 2.0);
	rudderShape = BRepBuilderAPI_Transform(rudderShape, rudderRot).Shape();
	BRepAlgoAPI_Fuse fuse(wingShape, rudderShape);
	if (!fuse.IsDone())
		return TopoDS_Shape();
	TopoDS_Shape fuseShape = fuse.Shape();
	gp_Trsf rudderOffsetTrsf;
	rudderOffsetTrsf.SetTranslation(gp_Vec(builderInfos["ShaftPos"].value, 0, 0));
	fuseShape = BRepBuilderAPI_Transform(fuseShape, rudderOffsetTrsf).Shape();
	
	return fuseShape;
}

TopoDS_Shape BaseWing::wingCut(TopoDS_Shape& wingShape, const TopoDS_Wire& rootChordWire)
{
	TopoDS_Shape forCutRootShape = shapeForCut(builderInfos["RChord"].value, rootChordWire, builderInfos["RootCurveXPoints"].PointSet, builderInfos["RootCurveZPoints"].PointSet);
	TopoDS_Shape cutShape;
	//与wingShape做布尔运算，再wingShape中切除 forCutRootShape部分
	//放样失败(空shape)直接跳过，避免布尔运算抛异常
	if (!forCutRootShape.IsNull())
	{
		try
		{
			BRepAlgoAPI_Cut cut(wingShape, forCutRootShape);
			cut.SetFuzzyValue(1.0e-4);
			cut.Build();
			if (cut.IsDone() && !cut.Shape().IsNull())
				cutShape = cut.Shape();
		}
		catch (Standard_Failure&)
		{
			//切除失败保留原形状
		}
	}
	//位移重置
	double maxZOffset = 0.0;
	for (double point : builderInfos["RootCurveZPoints"].PointSet)
		maxZOffset = qMax(maxZOffset, point);
	if (maxZOffset > 0.0)
	{
		gp_Trsf wingTrsf;
		wingTrsf.SetTranslation(gp_Vec(0.0, 0.0, -maxZOffset));//向下平移回z=0
		cutShape = BRepBuilderAPI_Transform(cutShape, wingTrsf, Standard_True).Shape();
	}
	return cutShape;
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
void BaseWing::SetParams(QMap<QString,ParaInfo> params)
{
	this->builderInfos = params;
}

/*
* @brief 返回构造参数
* @param
* @return 参数表
*/
const QMap<QString,ParaInfo>& BaseWing::Params() const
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
