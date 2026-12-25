#include "BaseHead1.h"
#include <cmath>
#include <Geom_BSplineCurve.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
BaseHead1::BaseHead1()
{
	builderInfos.push_back({ "Length",3600,"mm" });
	builderInfos.push_back({ "Radius",660,"mm" });
	builderInfos.push_back({ "index",0.5,"mm" });
}

BaseHead1::~BaseHead1()
{
}

bool BaseHead1::Build()
{
	m_shape.clear();
	//构造母线
	TopoDS_Wire generatrix = BuildSectionLine(builderInfos[0].value, builderInfos[1].value, builderInfos[2].value);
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

int BaseHead1::BuilderType() const
{
	return 0x003;
}

const QMap<QString, TopoDS_Shape>& BaseHead1::Shape() const
{
	return m_shape;
}

void BaseHead1::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& BaseHead1::Params() const
{
	return builderInfos;
}
void BaseHead1::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool BaseHead1::getSolid() const
{
	return this->isSolid;
}

std::vector<double> BaseHead1::GenerateRadiusSet(double Radius)
{
	std::vector<double> m_radiusSet;
	//定义法则曲线
	for (double i = 0; i <= 1; i += 0.001)
	{
		double R = Radius * (pow(i, builderInfos[2].value));
		m_radiusSet.push_back(R);
	}
	return m_radiusSet;
}

TopoDS_Wire BaseHead1::BuildSectionLine(double Length, double Radius, double index)
{
	radiusSet.clear();
	radiusSet = GenerateRadiusSet(Radius);
	double Interpolation = Length / radiusSet.size();
	int numPoints = radiusSet.size();
	TColgp_Array1OfPnt poles(1, numPoints);
	for (int i = 0; i < numPoints; ++i)
	{
		double x = (i == numPoints - 1) ? Length : (Length * i) / (numPoints - 1);
		poles.SetValue(i + 1, gp_Pnt(x, radiusSet[i], 0.0));
	}
	Handle(Geom_BSplineCurve) curve = GeomAPI_PointsToBSpline(poles, 4, 10, GeomAbs_C2, 1e-3);
	TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(curve);
	if (isSolid)
	{
		gp_Pnt lastPnt = poles.Value(numPoints);
		gp_Pnt startPnt = poles.Value(1);
		gp_Pnt endPnt(Length, 0.0, 0.0);
		TopoDS_Edge tailEdge = BRepBuilderAPI_MakeEdge(lastPnt, endPnt);
		TopoDS_Edge axisEdge = BRepBuilderAPI_MakeEdge(endPnt, startPnt);
		BRepBuilderAPI_MakeWire wire;
		wire.Add(edge);
		wire.Add(tailEdge);
		wire.Add(axisEdge);
		return wire.Wire();
	}
	BRepBuilderAPI_MakeWire wire;
	wire.Add(edge);
	return wire.Wire();
}


