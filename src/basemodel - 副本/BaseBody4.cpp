#include "BaseBody4.h"
BaseBody4::BaseBody4()
{
	builderInfos.push_back({ "Length1",40,"mm" });
	builderInfos.push_back({ "Length2",70,"mm" });
	builderInfos.push_back({ "Length3",40,"mm" });
	builderInfos.push_back({ "Length4",50,"mm" });
	builderInfos.push_back({ "Raduis0",60,"mm" });
	builderInfos.push_back({ "Raduis1",90,"mm" });
	builderInfos.push_back({ "Raduis2",60,"mm" });
	builderInfos.push_back({ "Raduis3",90,"mm" });
	builderInfos.push_back({ "Raduis4",40,"mm" });
}

BaseBody4::~BaseBody4()
{
}

bool BaseBody4::Build()
{
	m_shape.clear();
	//构造母线
	TopoDS_Wire generatrix = BuildSectionLine(builderInfos[0].value, builderInfos[1].value, builderInfos[2].value, builderInfos[3].value,
		builderInfos[4].value, builderInfos[5].value, builderInfos[6].value, builderInfos[7].value, builderInfos[8].value);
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

int BaseBody4::BuilderType() const
{
	return 0x104;
}

const QMap<QString, TopoDS_Shape>& BaseBody4::Shape() const
{
	return m_shape;
}

void BaseBody4::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& BaseBody4::Params() const
{
	return builderInfos;
}

void BaseBody4::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool BaseBody4::getSolid() const
{
	return this->isSolid;
}

TopoDS_Wire BaseBody4::BuildSectionLine(double Length0, double Length1, double Length2, double Length3,double Radius0, double Radius1, double Radius2, double Radius3, double Radius4) const
{
	if (isSolid)
	{
		gp_Pnt p1(0.0, Radius0, 0.0);
		gp_Pnt p2(Length0, Radius1, 0.0);
		gp_Pnt p3(Length0 + Length1, Radius2, 0.0);
		gp_Pnt p4(Length0 + Length1 + Length2, Radius3, 0.0);
		gp_Pnt p5(Length0 + Length1 + Length2 + Length3, Radius4, 0.0);
		//轴线点
		gp_Pnt p6(0.0, 0.0, 0.0);
		gp_Pnt p7(Length0 + Length1 + Length2 + Length3, 0.0, 0.0);
		TopoDS_Edge edge1 = BRepBuilderAPI_MakeEdge(p6, p1);
		TopoDS_Edge edge2 = BRepBuilderAPI_MakeEdge(p1, p2);
		TopoDS_Edge edge3 = BRepBuilderAPI_MakeEdge(p2, p3);
		TopoDS_Edge edge4 = BRepBuilderAPI_MakeEdge(p3, p4);
		TopoDS_Edge edge5 = BRepBuilderAPI_MakeEdge(p4, p5);
		TopoDS_Edge edge6 = BRepBuilderAPI_MakeEdge(p5, p7);
		BRepBuilderAPI_MakeWire wire;
		wire.Add(edge1);
		wire.Add(edge2);
		wire.Add(edge3);
		wire.Add(edge4);
		wire.Add(edge5);
		wire.Add(edge6);
		return wire.Wire();
	}
	gp_Pnt p1(0.0, Radius0, 0.0);
	gp_Pnt p2(Length0, Radius1, 0.0);
	gp_Pnt p3(Length0 + Length1, Radius2, 0.0);
	gp_Pnt p4(Length0 + Length1 + Length2, Radius3, 0.0);
	gp_Pnt p5(Length0 + Length1 + Length2+Length3, Radius4, 0.0);
	TopoDS_Edge edge1 = BRepBuilderAPI_MakeEdge(p1, p2);
	TopoDS_Edge edge2 = BRepBuilderAPI_MakeEdge(p2, p3);
	TopoDS_Edge edge3 = BRepBuilderAPI_MakeEdge(p3, p4);
	TopoDS_Edge edge4 = BRepBuilderAPI_MakeEdge(p4, p5);
	BRepBuilderAPI_MakeWire wire;
	wire.Add(edge1);
	wire.Add(edge2);
	wire.Add(edge3);
	wire.Add(edge4);
	return wire.Wire();
}
