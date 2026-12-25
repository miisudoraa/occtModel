#include "BaseHead3_2.h"
#include <cmath>
#include <Geom_BSplineCurve.hxx>
#include <GeomAPI_PointsToBSpline.hxx>
BaseHead3_2::BaseHead3_2()
{
	builderInfos.push_back({ "Length0",700,"mm" });
	builderInfos.push_back({ "Length1",700,"mm" });
	builderInfos.push_back({ "Radius0",700,"mm" });
	builderInfos.push_back({ "Radius1",700,"mm" });
	builderInfos.push_back({ "ROC",660,"mm" });
}

BaseHead3_2::~BaseHead3_2()
{
}

bool BaseHead3_2::Build()
{
	m_shape.clear();
	//构造母线
	TopoDS_Wire generatrix = BuildSectionLine(builderInfos[0].value, builderInfos[1].value+ builderInfos[0].value,
		builderInfos[2].value, builderInfos[3].value, builderInfos[4].value);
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

int BaseHead3_2::BuilderType() const
{
	return 0x008;
}

const QMap<QString, TopoDS_Shape>& BaseHead3_2::Shape() const
{
	return m_shape;
}

void BaseHead3_2::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& BaseHead3_2::Params() const
{
	return builderInfos;
}
void BaseHead3_2::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool BaseHead3_2::getSolid() const
{
	return this->isSolid;
}
std::vector<double> BaseHead3_2::GenerateRadiusSet(double Radius)
{
	std::vector<double> m_radiusSet;
	double Length = builderInfos[0].value;
	//定义法则曲线
	for (double i = 0; i <= 1; i += 0.001)
	{
		double R = Radius * (sqrt(1 - pow(((Length - i * Length) / Radius), 2)) - 1) + Radius;
		m_radiusSet.push_back(R);
	}
	return m_radiusSet;
}

TopoDS_Wire BaseHead3_2::BuildSectionLine(double headLength, double totalLength, double Radius0, double Radius1, double ROC)
{
	radiusSet.clear();
	radiusSet = GenerateRadiusSet(Radius0);
	double Interpolation = headLength / radiusSet.size();
	int numPoints = radiusSet.size();
	TColgp_Array1OfPnt poles(1, numPoints);
	for (int i = 0; i < numPoints; ++i)
	{
		double x = (i == numPoints - 1) ? headLength : (headLength * i) / (numPoints - 1);
		poles.SetValue(i + 1, gp_Pnt(x, radiusSet[i], 0.0));
	}
	Handle(Geom_BSplineCurve) curve = GeomAPI_PointsToBSpline(poles, 4, 10, GeomAbs_C2, 1e-3);
	TopoDS_Edge splineEdge = BRepBuilderAPI_MakeEdge(curve);
	gp_Pnt lastPnt = poles.Value(numPoints);
	gp_Pnt startPnt = poles.Value(1);
	gp_Pnt endPnt(totalLength, Radius1, 0.0);
	TopoDS_Edge tailEdge = BRepBuilderAPI_MakeEdge(lastPnt, endPnt);
	if (isSolid)
	{
		gp_Pnt endSolidPnt(totalLength, 0.0, 0.0);
		TopoDS_Edge tailSolidEdge = BRepBuilderAPI_MakeEdge(endPnt, endSolidPnt);
		TopoDS_Edge axisEdge = BRepBuilderAPI_MakeEdge(endSolidPnt, startPnt);
		BRepBuilderAPI_MakeWire wire;
		wire.Add(splineEdge);
		wire.Add(tailEdge);
		wire.Add(tailSolidEdge);
		wire.Add(axisEdge);
	}
	BRepBuilderAPI_MakeWire wire;
	wire.Add(splineEdge);
	wire.Add(tailEdge);
	return wire.Wire();
}


