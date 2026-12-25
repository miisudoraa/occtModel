#include "BaseBody1.h"
#include <BRepCheck_Analyzer.hxx>
BaseBody1::BaseBody1()
{
	builderInfos.push_back({"Length1",40,"mm"});
	builderInfos.push_back({"Radius0",50,"mm"});
	builderInfos.push_back({ "Radius1",60,"mm" });
}

BaseBody1::~BaseBody1()
{
}


bool BaseBody1::Build()
{
	m_shape.clear();
	//构造母线
	TopoDS_Wire generatrix = this->BuildSectionLine(builderInfos[0].value, builderInfos[1].value, builderInfos[2].value);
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
		if(!revol.IsDone())
			return false;
		buildShape = revol.Shape();
		m_shape.insert(QStringLiteral("实体"), buildShape);
	}
	else
	{
		//绕x轴旋转成壳体
		BRepPrimAPI_MakeRevol revol(generatrix,axis,2.0*M_PI, Standard_True);
		if (!revol.IsDone())
			return false;
		buildShape = revol.Shape();
		m_shape.insert(QStringLiteral("壳体"), buildShape);
	}

	return true;
}

int BaseBody1::BuilderType() const
{
	return 0x101;
}

const QMap<QString, TopoDS_Shape>& BaseBody1::Shape() const
{
	return m_shape;
}

void BaseBody1::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& BaseBody1::Params() const
{
	return builderInfos;

}

void BaseBody1::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool BaseBody1::getSolid() const
{
	return this->isSolid;
}

TopoDS_Wire BaseBody1::BuildSectionLine(double Length, double headRadius, double tailRadius) const
{
	//气动网格偏移量，名义母线不变，仅在尾端添加
	const double tailExt = (meshAllowance > 0) ? Length + meshAllowance : Length;
	if (isSolid)
	{
		gp_Pnt p1(0.0, 0.0, headRadius);
		gp_Pnt p2(tailExt, 0.0, tailRadius);
		gp_Pnt p3(tailExt, 0.0, 0.0);
		gp_Pnt p4(0.0, 0.0, 0.0);
		TopoDS_Edge e1 = BRepBuilderAPI_MakeEdge(p1, p2);
		TopoDS_Edge e2 = BRepBuilderAPI_MakeEdge(p2, p3);
		TopoDS_Edge e3 = BRepBuilderAPI_MakeEdge(p3, p4);
		TopoDS_Edge e4 = BRepBuilderAPI_MakeEdge(p4, p1);

		BRepBuilderAPI_MakeWire wire;
		wire.Add(e1);
		wire.Add(e2);
		wire.Add(e3);
		wire.Add(e4);
		return wire.Wire();
	}
	gp_Pnt p1(0.0, 0.0, headRadius);
	gp_Pnt p2(Length, 0.0, tailRadius);
	TopoDS_Edge edge1 = BRepBuilderAPI_MakeEdge(p1, p2);
	BRepBuilderAPI_MakeWire wire;
	wire.Add(edge1);
	return wire.Wire();
}
