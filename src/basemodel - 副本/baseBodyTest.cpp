#include "baseBodyTest.h"

BaseBody::BaseBody(PartType type = Body1):partType(type)
{
	initParams();
}

BaseBody::~BaseBody()
{
}

/*
* @brief 初始化构造器参数
* @param
* @return
*/
void BaseBody::initParams()
{
	ParamsByType(partType);//按类型初始化参数表
}

/*
* @brief 按类型进行参数差异化设计
* @param
* @return 参数表
*/
void BaseBody::ParamsByType(PartType type)
{
	//按类型重建参数表：参数名与默认值与原BaseBody*类保持一致
	builderInfos.clear();
	switch (type)
	{
	case Body1:
	{
		builderInfos["Length1"] = ParaInfo("Length1", 40, "mm");//身段长
		builderInfos["Radius0"] = ParaInfo("Radius0", 50, "mm");//前端半径
		builderInfos["Radius1"] = ParaInfo("Radius1", 60, "mm");//后端半径
		break;
	}
	case Body2:
	{
		builderInfos["Length1"] = ParaInfo("Length1", 200, "mm");//锥段长
		builderInfos["Length2"] = ParaInfo("Length2", 10, "mm");//等直段长
		builderInfos["Radius0"] = ParaInfo("Radius0", 100, "mm");//前端半径
		builderInfos["Radius1"] = ParaInfo("Radius1", 100, "mm");//后端半径
		break;
	}
	case Body3:
	{
		builderInfos["Length1"] = ParaInfo("Length1", 100, "mm");//第一段长
		builderInfos["Length2"] = ParaInfo("Length2", 100, "mm");//第二段长
		builderInfos["Length3"] = ParaInfo("Length3", 100, "mm");//第三段长
		builderInfos["Radius0"] = ParaInfo("Radius0", 100, "mm");//起始半径
		builderInfos["Radius1"] = ParaInfo("Radius1", 50, "mm");//第一段末端半径
		builderInfos["Radius2"] = ParaInfo("Radius2", 70, "mm");//第二段末端半径
		builderInfos["Radius3"] = ParaInfo("Radius3", 50, "mm");//第三段末端半径
		break;
	}
	case Body4:
	{
		builderInfos["Length1"] = ParaInfo("Length1", 40, "mm");//第一段长
		builderInfos["Length2"] = ParaInfo("Length2", 70, "mm");//第二段长
		builderInfos["Length3"] = ParaInfo("Length3", 40, "mm");//第三段长
		builderInfos["Length4"] = ParaInfo("Length4", 50, "mm");//第四段长
		builderInfos["Raduis0"] = ParaInfo("Raduis0", 60, "mm");//起始半径
		builderInfos["Raduis1"] = ParaInfo("Raduis1", 90, "mm");//第一段末端半径
		builderInfos["Raduis2"] = ParaInfo("Raduis2", 60, "mm");//第二段末端半径
		builderInfos["Raduis3"] = ParaInfo("Raduis3", 90, "mm");//第三段末端半径
		builderInfos["Raduis4"] = ParaInfo("Raduis4", 40, "mm");//第四段末端半径
		break;
	}
	case Body5:
	{
		builderInfos["Length1"] = ParaInfo("Length1", 40, "mm");//第一段长
		builderInfos["Length2"] = ParaInfo("Length2", 30, "mm");//第二段长
		builderInfos["Length3"] = ParaInfo("Length3", 40, "mm");//第三段长
		builderInfos["Length4"] = ParaInfo("Length4", 40, "mm");//第四段长
		builderInfos["Length5"] = ParaInfo("Length5", 20, "mm");//第五段长
		builderInfos["Raduis0"] = ParaInfo("Raduis0", 20, "mm");//起始半径
		builderInfos["Raduis1"] = ParaInfo("Raduis1", 50, "mm");//第一段末端半径
		builderInfos["Raduis2"] = ParaInfo("Raduis2", 40, "mm");//第二段末端半径
		builderInfos["Raduis3"] = ParaInfo("Raduis3", 60, "mm");//第三段末端半径
		builderInfos["Raduis4"] = ParaInfo("Raduis4", 40, "mm");//第四段末端半径
		builderInfos["Raduis5"] = ParaInfo("Raduis5", 60, "mm");//第五段末端半径
		break;
	}
	default:
		break;
	}
}

/*
* @brief 按类型生成母线点集
* @param
* @return 有序点集（实体按轴线起点->母线->轴线终点排布）
*/
std::vector<gp_Pnt> BaseBody::BuildSectionPoints() const
{
	std::vector<gp_Pnt> points;
	switch (partType)
	{
	case Body1:
	{
		//单段身部：前后端半径由Radius0/Radius1给出，母线在x-z平面
		const double Length = GetParam("Length1");//身段长
		if (isSolid)
		{
			//气动网格偏移量，名义母线不变，仅在尾端添加
			const double tailExt = (meshAllowance > 0) ? Length + meshAllowance : Length;
			points.emplace_back(0.0, 0.0, 0.0);//轴线起点
			points.emplace_back(0.0, 0.0, GetParam("Radius0"));//前端半径
			points.emplace_back(tailExt, 0.0, GetParam("Radius1"));//后端半径
			points.emplace_back(tailExt, 0.0, 0.0);//尾端落轴
		}
		else
		{
			points.emplace_back(0.0, 0.0, GetParam("Radius0"));//前端半径
			points.emplace_back(Length, 0.0, GetParam("Radius1"));//后端半径
		}
		break;
	}
	case Body2:
	{
		//等直段 + 锥段，母线在x-y平面
		const double Offset = GetParam("Length2");//等直段长
		const double Length = GetParam("Length1");//锥段长
		if (isSolid)
			points.emplace_back(0.0, 0.0, 0.0);//轴线起点
		points.emplace_back(0.0, GetParam("Radius0"), 0.0);//前端半径
		points.emplace_back(Offset, GetParam("Radius0"), 0.0);//等直段末端
		points.emplace_back(Offset + Length, GetParam("Radius1"), 0.0);//锥段末端
		if (isSolid)
			points.emplace_back(Offset + Length, 0.0, 0.0);//尾端落轴
		break;
	}
	case Body3:
	{
		//三段锥段，向-x方向延伸，母线在x-y平面
		const double L0 = GetParam("Length1"), L1 = GetParam("Length2"), L2 = GetParam("Length3");
		if (isSolid)
			points.emplace_back(0.0, 0.0, 0.0);//轴线起点
		points.emplace_back(0.0, GetParam("Radius0"), 0.0);//起始半径
		points.emplace_back(-L0, GetParam("Radius1"), 0.0);//第一段末端
		points.emplace_back(-L0 - L1, GetParam("Radius2"), 0.0);//第二段末端
		points.emplace_back(-L0 - L1 - L2, GetParam("Radius3"), 0.0);//第三段末端
		if (isSolid)
			points.emplace_back(-L0 - L1 - L2, 0.0, 0.0);//尾端落轴
		break;
	}
	case Body4:
	{
		//四段锥段，母线在x-y平面
		const double L0 = GetParam("Length1"), L1 = GetParam("Length2");
		const double L2 = GetParam("Length3"), L3 = GetParam("Length4");
		if (isSolid)
			points.emplace_back(0.0, 0.0, 0.0);//轴线起点
		points.emplace_back(0.0, GetParam("Raduis0"), 0.0);//起始半径
		points.emplace_back(L0, GetParam("Raduis1"), 0.0);//第一段末端
		points.emplace_back(L0 + L1, GetParam("Raduis2"), 0.0);//第二段末端
		points.emplace_back(L0 + L1 + L2, GetParam("Raduis3"), 0.0);//第三段末端
		points.emplace_back(L0 + L1 + L2 + L3, GetParam("Raduis4"), 0.0);//第四段末端
		if (isSolid)
			points.emplace_back(L0 + L1 + L2 + L3, 0.0, 0.0);//尾端落轴
		break;
	}
	case Body5:
	{
		//五段锥段，母线在x-y平面
		const double L0 = GetParam("Length1"), L1 = GetParam("Length2"), L2 = GetParam("Length3");
		const double L3 = GetParam("Length4"), L4 = GetParam("Length5");
		if (isSolid)
			points.emplace_back(0.0, 0.0, 0.0);//轴线起点
		points.emplace_back(0.0, GetParam("Raduis0"), 0.0);//起始半径
		points.emplace_back(L0, GetParam("Raduis1"), 0.0);//第一段末端
		points.emplace_back(L0 + L1, GetParam("Raduis2"), 0.0);//第二段末端
		points.emplace_back(L0 + L1 + L2, GetParam("Raduis3"), 0.0);//第三段末端
		points.emplace_back(L0 + L1 + L2 + L3, GetParam("Raduis4"), 0.0);//第四段末端
		points.emplace_back(L0 + L1 + L2 + L3 + L4, GetParam("Raduis5"), 0.0);//第五段末端
		if (isSolid)
			points.emplace_back(L0 + L1 + L2 + L3 + L4, 0.0, 0.0);//尾端落轴
		break;
	}
	default:
		break;
	}
	return points;
}

/*
* @brief 点集连成母线线框
* @param points 母线点集 / closed 是否首尾相连
* @return 母线wire
*/
TopoDS_Wire BaseBody::ConnectPoints(const std::vector<gp_Pnt>& points, bool closed) const
{
	if (points.size() < 2)
		return TopoDS_Wire();
	BRepBuilderAPI_MakeWire wire;
	for (size_t k = 0; k + 1 < points.size(); ++k)
	{
		wire.Add(BRepBuilderAPI_MakeEdge(points[k], points[k + 1]));
	}
	if (closed)
		wire.Add(BRepBuilderAPI_MakeEdge(points.back(), points.front()));
	return wire.Wire();
}

/*
* @brief 执行几何构建
* @param
* @return true构建成功/false构建失败
*/
bool BaseBody::Build()
{
	m_shape.clear();
	//构造母线：只有第一个身段的实体母线与原实现一样首尾相连
	TopoDS_Wire generatrix = ConnectPoints(BuildSectionPoints(), isSolid && partType == Body1);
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
void BaseBody::setPartType(PartType type)
{
	this->partType = type;
	initParams();//切换类型后按新类型重建参数表
}

/*
* @brief 返回part类型
* @param
* @return part类型
*/
int BaseBody::BuilderType() const
{
	return partType;
}

/*
* @brief 返回shape容器
* @param
* @return shape容器
*/
const QMap<QString, TopoDS_Shape>& BaseBody::Shape() const
{
	return m_shape;
}

/*
* @brief 设置构造参数
* @param params 参数表
* @return
*/
void BaseBody::SetParams(std::map<std::string, ParaInfo> params)
{
	this->builderInfos = params;
}

/*
* @brief 返回构造参数
* @param
* @return 参数表
*/
const std::map<std::string, ParaInfo>& BaseBody::Params() const
{
	return builderInfos;
}

/*
* @brief 设置几何模型类型
* @param isSolid true 实体 false 壳体
* @return
*/
void BaseBody::setSolid(bool isSolid)
{
	//身部实体与壳体结构不同，按调用设置
	this->isSolid = isSolid;
}

/*
* @brief 返回几何模型类型
* @param
* @return true 实体 false 壳体
*/
bool BaseBody::getSolid() const
{
	return this->isSolid;
}

/*
* @brief 按名字取参数值
* @param name 参数名 / defaultValue 参数不存在时的默认值
* @return 参数值
*/
double BaseBody::GetParam(const char* name, double defaultValue) const
{
	auto it = builderInfos.find(name);
	return it == builderInfos.end() ? defaultValue : it->second.value;
}
