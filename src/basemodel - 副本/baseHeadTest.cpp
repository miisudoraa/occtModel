#include "baseHeadTest.h"
#include <cmath>
#include <Geom_BSplineCurve.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
#include <GeomAPI_Interpolate.hxx>
#include <TColgp_HArray1OfPnt.hxx>

BaseHead::BaseHead(PartType type = Head0):partType(type)
{
	initParams();
}

BaseHead::~BaseHead()
{
}

/*
* @brief 初始化构造器参数
* @param
* @return
*/
void BaseHead::initParams()
{
	ParamsByType(partType);//按类型初始化参数表
}

/*
* @brief 按类型进行参数差异化设计
* @param
* @return 参数表
*/
void BaseHead::ParamsByType(PartType type)
{
	//按类型重建参数表：参数名与默认值与原BaseHead*类保持一致
	builderInfos.clear();
	switch (type)
	{
	case Head0:
	{
		builderInfos["Length"] = ParaInfo("Length", 3660, "mm");//头部长
		builderInfos["Radius"] = ParaInfo("Radius", 660, "mm");//头底部半径
		break;
	}
	case Head0_2:
	{
		builderInfos["Length0"] = ParaInfo("Length0", 3660, "mm");//头段长
		builderInfos["Length1"] = ParaInfo("Length1", 2000, "mm");//直段长
		builderInfos["Radius0"] = ParaInfo("Radius0", 860, "mm");//头段底部半径
		builderInfos["Radius1"] = ParaInfo("Radius1", 960, "mm");//尾端半径
		break;
	}
	case Head1:
	{
		builderInfos["Length"] = ParaInfo("Length", 3600, "mm");//头部长
		builderInfos["Radius"] = ParaInfo("Radius", 660, "mm");//头底部半径
		builderInfos["index"] = ParaInfo("index", 0.5, "mm");//母线指数
		break;
	}
	case Head1_2:
	{
		builderInfos["Length0"] = ParaInfo("Length0", 3660, "mm");//头段长
		builderInfos["Length1"] = ParaInfo("Length1", 1000, "mm");//直段长
		builderInfos["Radius0"] = ParaInfo("Radius0", 660, "mm");//头段底部半径
		builderInfos["Radius1"] = ParaInfo("Radius1", 660, "mm");//尾端半径
		builderInfos["index"] = ParaInfo("index", 0.5, "mm");//母线指数
		break;
	}
	case Head2:
	{
		builderInfos["Length"] = ParaInfo("Length", 3660, "mm");//头部长
		builderInfos["Radius"] = ParaInfo("Radius", 660, "mm");//头底部半径
		break;
	}
	case Head2_2:
	{
		builderInfos["Length0"] = ParaInfo("Length0", 3660, "mm");//头段长
		builderInfos["Length1"] = ParaInfo("Length1", 1000, "mm");//直段长
		builderInfos["Radius0"] = ParaInfo("Radius0", 660, "mm");//头段底部半径
		builderInfos["Radius1"] = ParaInfo("Radius1", 660, "mm");//尾端半径
		break;
	}
	case Head3:
	{
		builderInfos["Length"] = ParaInfo("Length", 700, "mm");//头部长
		builderInfos["Radius"] = ParaInfo("Radius", 700, "mm");//头底部半径
		builderInfos["ROC"] = ParaInfo("ROC", 600, "mm");//母线曲率半径（原类此处参数名重复为Length）
		break;
	}
	case Head3_2:
	{
		builderInfos["Length0"] = ParaInfo("Length0", 700, "mm");//头段长
		builderInfos["Length1"] = ParaInfo("Length1", 700, "mm");//直段长
		builderInfos["Radius0"] = ParaInfo("Radius0", 700, "mm");//头段底部半径
		builderInfos["Radius1"] = ParaInfo("Radius1", 700, "mm");//尾端半径
		builderInfos["ROC"] = ParaInfo("ROC", 660, "mm");//母线曲率半径
		break;
	}
	case Head4:
	{
		builderInfos["Length"] = ParaInfo("Length", 3600, "mm");//头部长
		builderInfos["Radius"] = ParaInfo("Radius", 660, "mm");//头底部半径
		break;
	}
	case Head4_2:
	{
		builderInfos["Length0"] = ParaInfo("Length0", 3600, "mm");//头段长
		builderInfos["Length1"] = ParaInfo("Length1", 660, "mm");//直段长
		builderInfos["Radius0"] = ParaInfo("Radius0", 660, "mm");//头段底部半径
		builderInfos["Radius1"] = ParaInfo("Radius1", 660, "mm");//尾端半径
		break;
	}
	case Custom_Head:
	{
		builderInfos["Length"] = ParaInfo("Length", 3660, "mm");//头部长
		builderInfos["Radius"] = ParaInfo("Radius", 660, "mm");//头底部半径
		ParaInfo lengInfo;
		lengInfo.name = "XPoints";
		lengInfo.PointSet = { 0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0 };
		builderInfos["XPoints"] = lengInfo;//母线长度归一化点集
		ParaInfo thickInfo;
		thickInfo.name = "YPoints";
		thickInfo.PointSet = { 0.0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1.0 };
		builderInfos["YPoints"] = thickInfo;//母线半径归一化点集
		break;
	}
	default:
		break;
	}
}

/*
* @brief 半径法则曲线
* @param i 归一化长度(0~1) / headLength 头段长度 / Radius 头段底部半径
* @return 该位置的半径
*/
double BaseHead::RadiusLaw(double i, double headLength, double Radius) const
{
	switch (partType)
	{
	case Head0:
	case Head0_2:
	{
		//椭圆母线
		double theta = acos(1 - 2 * i);
		return Radius / sqrt(PI) * sqrt(theta - 0.5 * sin(2 * theta));
	}
	case Head1:
	case Head1_2:
		//指数母线
		return Radius * pow(i, GetParam("index", 0.5));
	case Head2:
	case Head2_2:
		//抛物线母线
		return 2 * Radius * i - i * i * Radius;
	case Head3:
	case Head3_2:
		//圆弧母线
		return Radius * (sqrt(1 - pow((headLength - i * headLength) / Radius, 2)) - 1) + Radius;
	case Head4:
	case Head4_2:
		//直线母线
		return Radius * i;
	default:
		//自定义头由点集给出母线，不走法则曲线
		return Radius * i;
	}
}

/*
* @brief 按法则采样母线点集
* @param headLength 头段长度 / Radius 头段底部半径
* @return 母线点集（x由0到headLength，y由法则给出）
*/
std::vector<gp_Pnt> BaseHead::SampleGeneratrix(double headLength, double Radius) const
{
	const int numPoints = 1001;//采样密度与原实现保持一致
	std::vector<gp_Pnt> poles;
	poles.reserve(numPoints);
	for (int k = 0; k < numPoints; ++k)
	{
		double i = static_cast<double>(k) / static_cast<double>(numPoints - 1);//归一化长度
		poles.emplace_back(headLength * i, RadiusLaw(i, headLength, Radius), 0.0);
	}
	return poles;
}

/*
* @brief 母线点集拟合为样条边
* @param poles 母线点集
* @return 样条边
*/
TopoDS_Edge BaseHead::FitGeneratrix(const std::vector<gp_Pnt>& poles) const
{
	if (poles.size() < 2)
		return TopoDS_Edge();
	TColgp_Array1OfPnt array(1, static_cast<Standard_Integer>(poles.size()));
	for (size_t k = 0; k < poles.size(); ++k)
		array.SetValue(static_cast<Standard_Integer>(k) + 1, poles[k]);
	Handle(Geom_BSplineCurve) curve = GeomAPI_PointsToBSpline(array, 4, 10, GeomAbs_C2, 1e-3);
	if (curve.IsNull())
		return TopoDS_Edge();
	return BRepBuilderAPI_MakeEdge(curve);
}

/*
* @brief 单段头母线线框构建
* @param Length 头部长 / Radius 头底部半径
* @return 母线wire
*/
TopoDS_Wire BaseHead::BuildSectionLine(double Length, double Radius) const
{
	std::vector<gp_Pnt> poles = SampleGeneratrix(Length, Radius);
	TopoDS_Edge splineEdge = FitGeneratrix(poles);
	if (splineEdge.IsNull())
		return TopoDS_Wire();

	BRepBuilderAPI_MakeWire wire;
	wire.Add(splineEdge);
	if (!isSolid)
		return wire.Wire();//壳体只需要母线

	//实体：尾端落轴，再沿轴回到起点，闭合母线
	gp_Pnt startPnt = poles.front();
	gp_Pnt lastPnt = poles.back();
	gp_Pnt axisPnt(Length, 0.0, 0.0);
	wire.Add(BRepBuilderAPI_MakeEdge(lastPnt, axisPnt));
	wire.Add(BRepBuilderAPI_MakeEdge(axisPnt, startPnt));
	return wire.Wire();
}

/*
* @brief 两段头母线线框构建
* @param headLength 头段长 / totalLength 总长 / Radius0 头段底部半径 / Radius1 尾端半径
* @return 母线wire
*/
TopoDS_Wire BaseHead::BuildSectionLine(double headLength, double totalLength, double Radius0, double Radius1) const
{
	std::vector<gp_Pnt> poles = SampleGeneratrix(headLength, Radius0);
	TopoDS_Edge splineEdge = FitGeneratrix(poles);
	if (splineEdge.IsNull())
		return TopoDS_Wire();

	gp_Pnt startPnt = poles.front();
	gp_Pnt lastPnt = poles.back();
	gp_Pnt tailPnt(totalLength, Radius1, 0.0);

	BRepBuilderAPI_MakeWire wire;
	wire.Add(splineEdge);
	wire.Add(BRepBuilderAPI_MakeEdge(lastPnt, tailPnt));//直段或锥段母线
	if (!isSolid)
		return wire.Wire();//壳体只需要母线与直段

	//实体：尾端落轴，再沿轴回到起点，闭合母线
	gp_Pnt axisPnt(totalLength, 0.0, 0.0);
	wire.Add(BRepBuilderAPI_MakeEdge(tailPnt, axisPnt));
	wire.Add(BRepBuilderAPI_MakeEdge(axisPnt, startPnt));
	return wire.Wire();
}

/*
* @brief 自定义头母线线框构建
* @param X 归一化长度点集 / Y 归一化半径点集 / Length 头部长 / Radius 头底部半径
* @return 母线wire
*/
TopoDS_Wire BaseHead::BuildSectionLine(QVector<double> X, QVector<double> Y, double Length, double Radius) const
{
	if (X.size() != Y.size() || X.size() < 2)
		return TopoDS_Wire();
	//归一化点集 -> 实际坐标点集
	std::vector<gp_Pnt> curveSet;
	curveSet.reserve(X.size() + 1);
	for (int k = 0; k < X.size(); ++k)
	{
		curveSet.emplace_back(X[k] * Length, Y[k] * Radius, 0.0);
	}
	if (isSolid)
		curveSet.emplace_back(curveSet.back().X(), 0.0, 0.0);//实体尾端落轴

	//点集插值成曲线
	Handle(TColgp_HArray1OfPnt) points = new TColgp_HArray1OfPnt(1, static_cast<Standard_Integer>(curveSet.size()));
	for (int k = 0; k < static_cast<int>(curveSet.size()); ++k)
	{
		points->SetValue(k + 1, curveSet[k]);
	}
	GeomAPI_Interpolate interpolate(points, Standard_False, 1e-6);
	interpolate.Perform();
	if (!interpolate.IsDone())
		return TopoDS_Wire();
	Handle(Geom_BSplineCurve) curve = interpolate.Curve();
	if (curve.IsNull())
		return TopoDS_Wire();
	//在插值曲线上重新等分采样，再拟合为样条
	const int numPoints = 1001;
	std::vector<gp_Pnt> poles;
	poles.reserve(numPoints);
	Standard_Real first = curve->FirstParameter();
	Standard_Real last = curve->LastParameter();
	for (int k = 0; k < numPoints; ++k)
	{
		Standard_Real u = first + (last - first) * static_cast<Standard_Real>(k) / static_cast<Standard_Real>(numPoints - 1);
		gp_Pnt pnt;
		curve->D0(u, pnt);
		poles.push_back(pnt);
	}
	TopoDS_Edge edge = FitGeneratrix(poles);
	if (edge.IsNull())
		return TopoDS_Wire();

	BRepBuilderAPI_MakeWire wire;
	wire.Add(edge);
	return wire.Wire();
}

/*
* @brief 执行几何构建
* @param
* @return true构建成功/false构建失败
*/
bool BaseHead::Build()
{
	m_shape.clear();
	//构造母线
	TopoDS_Wire generatrix;
	switch (partType)
	{
	case Custom_Head:
	{
		auto lengSet = builderInfos.find("XPoints");
		auto thickSet = builderInfos.find("YPoints");
		if (lengSet == builderInfos.end() || thickSet == builderInfos.end())
			return false;
		generatrix = BuildSectionLine(lengSet->second.PointSet, thickSet->second.PointSet, GetParam("Length", 3660), GetParam("Radius", 660));
		break;
	}
	case Head0_2:
	case Head1_2:
	case Head2_2:
	case Head3_2:
	case Head4_2:
		//两段头：头段母线 + 直段母线
		generatrix = BuildSectionLine(GetParam("Length0"), GetParam("Length0") + GetParam("Length1"), GetParam("Radius0"), GetParam("Radius1"));
		break;
	default:
		//单段头：只有一条母线
		generatrix = BuildSectionLine(GetParam("Length"), GetParam("Radius"));
		break;
	}
	if (generatrix.IsNull())
		return false;

	//母线绕x轴旋转：实体先封成面，壳体直接旋转母线
	gp_Ax1 axis(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
	TopoDS_Shape buildShape;
	if (isSolid)
	{
		BRepBuilderAPI_MakeFace makeFace(generatrix);
		if (!makeFace.IsDone())
		{
			std::cout << "MakeFace failed" << std::endl;
			return false;
		}
		BRepPrimAPI_MakeRevol revol(makeFace, axis, 2.0 * M_PI, Standard_True);
		if (!revol.IsDone())
			return false;
		buildShape = revol.Shape();
		m_shape.insert(QStringLiteral("实体"), buildShape);
	}
	else
	{
		//绕x轴旋转成壳体
		BRepPrimAPI_MakeRevol revol(generatrix, axis, 2.0 * M_PI, Standard_True);
		if (!revol.IsDone())
			return false;
		buildShape = revol.Shape();
		m_shape.insert(QStringLiteral("壳体"), buildShape);
	}
	return true;
}

/*
* @brief 设置part类型
* @param type part类型
* @return
*/
void BaseHead::setPartType(PartType type)
{
	this->partType = type;
	initParams();//切换类型后按新类型重建参数表
}

/*
* @brief 返回part类型
* @param
* @return part类型
*/
int BaseHead::BuilderType() const
{
	return partType;
}

/*
* @brief 返回shape容器
* @param
* @return shape容器
*/
const QMap<QString, TopoDS_Shape>& BaseHead::Shape() const
{
	return m_shape;
}

/*
* @brief 设置构造参数
* @param params 参数表
* @return
*/
void BaseHead::SetParams(std::map<std::string, ParaInfo> params)
{
	this->builderInfos = params;
}

/*
* @brief 返回构造参数
* @param
* @return 参数表
*/
const std::map<std::string, ParaInfo>& BaseHead::Params() const
{
	return builderInfos;
}

/*
* @brief 设置几何模型类型
* @param isSolid true 实体 false 壳体
* @return
*/
void BaseHead::setSolid(bool isSolid)
{
	//头部实体与壳体结构不同，按调用设置
	this->isSolid = isSolid;
}

/*
* @brief 返回几何模型类型
* @param
* @return true 实体 false 壳体
*/
bool BaseHead::getSolid() const
{
	return this->isSolid;
}

/*
* @brief 按名字取参数值
* @param name 参数名 / defaultValue 参数不存在时的默认值
* @return 参数值
*/
double BaseHead::GetParam(const char* name, double defaultValue) const
{
	auto it = builderInfos.find(name);
	return it == builderInfos.end() ? defaultValue : it->second.value;
}
