#include "BaseBody2.h"

BaseBody2::BaseBody2()
{
	builderInfos.push_back({ "Length1",200,"mm" });
	builderInfos.push_back({ "Length2",10,"mm" });
	builderInfos.push_back({ "Radius0",100,"mm" });
	builderInfos.push_back({ "Radius1",100,"mm" });
}

BaseBody2::~BaseBody2()
{
}

bool BaseBody2::Build()
{
	m_shape.clear();
	//构造母线
	TopoDS_Wire generatrix = BuildSectionLine(builderInfos[1].value, builderInfos[0].value, builderInfos[2].value, builderInfos[3].value);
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

int BaseBody2::BuilderType() const
{
	return 0x102;
}

const QMap<QString, TopoDS_Shape>& BaseBody2::Shape() const
{
	return m_shape;
}

void BaseBody2::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& BaseBody2::Params() const
{
	return builderInfos;
}
void BaseBody2::setSolid(bool isSolid)
{
	this->isSolid = isSolid;
}

bool BaseBody2::getSolid() const
{
	return this->isSolid;
}


TopoDS_Wire BaseBody2::BuildSectionLine(
	double Offset,
	double Length,
	double headRadius,
	double tailRadius) const
{
	if (isSolid)
	{
		gp_Pnt p1(0.0, headRadius, 0.0);
		gp_Pnt p2(Offset, headRadius, 0.0);
		gp_Pnt p3(Offset + Length, tailRadius, 0.0);
		//轴线点
		gp_Pnt p4(0.0, 0.0, 0.0);
		gp_Pnt p5(Offset + Length, 0.0, 0.0);
		TopoDS_Edge edge1 = BRepBuilderAPI_MakeEdge(p4, p1);
		TopoDS_Edge edge2 = BRepBuilderAPI_MakeEdge(p1, p2);
		TopoDS_Edge edge3 = BRepBuilderAPI_MakeEdge(p2, p3);
		TopoDS_Edge edge4 = BRepBuilderAPI_MakeEdge(p3, p5);
		BRepBuilderAPI_MakeWire wire;
		wire.Add(edge1);
		wire.Add(edge2);
		wire.Add(edge3);
		wire.Add(edge4);
		return wire.Wire();
	}
	gp_Pnt p1(0.0, headRadius,0.0 );
	gp_Pnt p2(Offset, headRadius,0.0);
	gp_Pnt p3(Offset+Length, tailRadius, 0.0);
	TopoDS_Edge edge1 = BRepBuilderAPI_MakeEdge(p1, p2);
	TopoDS_Edge edge2 = BRepBuilderAPI_MakeEdge(p2, p3);
	BRepBuilderAPI_MakeWire wire;
	wire.Add(edge1);
	wire.Add(edge2);
	return wire.Wire();
}
