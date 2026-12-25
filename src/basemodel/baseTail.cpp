#include "baseTail.h"
#include <TColgp_HArray1OfPnt.hxx>

BaseTail::BaseTail(PartType type) :partType(type)
{
	initParams();
}

BaseTail::~BaseTail()
{
}

/*
* @brief 初始化构造器参数
* @param
* @return
*/
void BaseTail::initParams()
{
	builderInfos["leadingLength"] = ParaInfo("leadingLength", 40, "mm");//第一段长
	builderInfos["leadingRadius1"] = ParaInfo("leadingRadius1", 20, "mm");//第一段半径
	builderInfos["leadingRadius2"] = ParaInfo("leadingRadius2", 20, "mm");//第一段半径
	ParaInfo rearLengthPointSet("rearLengthPoints", 0, "mm");//第二段长度点集
	rearLengthPointSet.PointSet = {};
	builderInfos["rearLengthPoints"] = rearLengthPointSet;
	ParaInfo rearRadiusPointSet("rearRadiusPoints", 0, "mm");//第二段长度点集
	rearRadiusPointSet.PointSet = {};
	builderInfos["rearRadiusPoints"] = rearRadiusPointSet;
}

/*
* @brief 按类型进行参数差异化设计
* @param
* @return 参数表
*/
void BaseTail::ParamsByType(PartType type)
{
	//目前无差异化设计
}

/*
* @brief 前端直线后端曲线点集连成母线线框
* @param leadingLength 前端直线长度 leadingRadius 前端前缘半径 rearLengthPoints1 前端后缘半径 rearLengthPoints2 后端曲线长度点集 rearRadiusPoints 后端曲线半径点集 closed 是否首尾相连
* @return 母线wire
*/
TopoDS_Wire BaseTail::ConnectPoints(const double leadingLength, const double leadingRadius1, const double leadingRadius2, const QVector<double>& rearLengthPoints, const QVector<double>& rearRadiusPoints, bool closed) const
{
	bool hasLeading = leadingLength != 0 && leadingRadius1 != 0 && leadingRadius2 != 0;//如果前缘参数有一个为零，则不生成前缘直线段
	bool hasRear = !rearLengthPoints.empty() && !rearRadiusPoints.empty();//如果后缘参数有一个为空，则不生成后缘曲线段
	if (rearLengthPoints.size() != rearRadiusPoints.size())
	{
		hasRear = false;
	}
	if (hasLeading && rearLengthPoints[0] != leadingLength)
	{
		hasRear = false;
	}
	if (hasLeading && rearRadiusPoints[0] != leadingRadius2)
	{
		hasRear = false;
	}
	TopoDS_Edge leadingEdge;
	TopoDS_Edge rearEdge;

	if (hasLeading)
	{
		std::vector<gp_Pnt> points;
		points.emplace_back(0.0, leadingRadius1, 0.0);//前端直线起点
		points.push_back(gp_Pnt(leadingLength, leadingRadius2, 0.0));//前端直线终点
		leadingEdge = BRepBuilderAPI_MakeEdge(points[0], points[1]);
	}
	//后端曲线点集
	if (hasRear)
	{
		std::vector<gp_Pnt> points;
		for (size_t i = 0; i < rearLengthPoints.size(); i++)
		{
			points.emplace_back(rearLengthPoints[i], rearRadiusPoints[i],0.0);
		}
		const int rearIndex = points.size();
		TColgp_Array1OfPnt rear(1, rearIndex);
		for (int i = 0; i < rearIndex; ++i)
		{
			rear.SetValue(i + 1, points[i]);
		}
		GeomAPI_PointsToBSpline rearFit(rear, 3, 6, GeomAbs_C2, 1.0e-6);
		if (!rearFit.IsDone())
			return TopoDS_Wire();
		rearEdge = BRepBuilderAPI_MakeEdge(rearFit.Curve());
	}
	if(!hasLeading&&!hasRear)
		return TopoDS_Wire();

	BRepBuilderAPI_MakeWire wire;
	if (hasLeading)
		wire.Add(leadingEdge);
	if (hasRear)
		wire.Add(rearEdge);
	return wire.Wire();
}

/*
* @brief 执行几何构建
* @param
* @return true构建成功/false构建失败
*/
bool BaseTail::Build()
{
	m_shape.clear();
	TopoDS_Wire generatrix = ConnectPoints(builderInfos["leadingLength"].value, builderInfos["leadingRadius1"].value, builderInfos["leadingRadius2"].value, builderInfos["rearLengthPoints"].PointSet, builderInfos["rearRadiusPoints"].PointSet, isSolid);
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
void BaseTail::setPartType(PartType type)
{
	this->partType = type;
	initParams();//切换类型后按新类型重建参数表
}

/*
* @brief 返回part类型
* @param
* @return part类型
*/
int BaseTail::BuilderType() const
{
	return partType;
}

/*
* @brief 返回shape容器
* @param
* @return shape容器
*/
const QMap<QString, TopoDS_Shape>& BaseTail::Shape() const
{
	return m_shape;
}

/*
* @brief 设置构造参数
* @param params 参数表
* @return
*/
void BaseTail::SetParams(QMap<QString, ParaInfo> params)
{
	this->builderInfos = params;
}

/*
* @brief 返回构造参数
* @param
* @return 参数表
*/
const QMap<QString, ParaInfo>& BaseTail::Params() const
{
	return builderInfos;
}

/*
* @brief 设置几何模型类型
* @param isSolid true 实体 false 壳体
* @return
*/
void BaseTail::setSolid(bool isSolid)
{
	//身部实体与壳体结构不同，按调用设置
	this->isSolid = isSolid;
}

/*
* @brief 返回几何模型类型
* @param
* @return true 实体 false 壳体
*/
bool BaseTail::getSolid() const
{
	return this->isSolid;
}
