#include "CustomHead.h"
#include <GeomAPI_Interpolate.hxx>
#include "GeomAPI_PointsToBSpline.hxx"
CustomHead::CustomHead()
{
	builderInfos.push_back({ "Length",3660,"mm" });
	builderInfos.push_back({ "Radius",660,"mm" });
	ParaInfo infoX;
	infoX.name = "XPoints";
	infoX.PointSet = { 0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1 };
	builderInfos.push_back(infoX);
	ParaInfo infoY;
	infoY.name = "YPoints";
	infoY.PointSet = { 0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.7, 0.8, 0.9, 1 };
	builderInfos.push_back(infoY);
}

CustomHead::~CustomHead()
{
}
bool CustomHead::Build()
{
	m_shape.clear();
	//构造母线
	TopoDS_Wire generatrix = BuildSectionLine(builderInfos[0].value, builderInfos[1].value);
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


int CustomHead::BuilderType() const
{
	return 0x011;
}

const QMap<QString, TopoDS_Shape>& CustomHead::Shape() const
{
	return m_shape;
}

void CustomHead::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& CustomHead::Params() const
{
	return builderInfos;
}

void CustomHead::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool CustomHead::getSolid() const
{
	return this->isSolid;
}

std::vector<gp_Pnt> CustomHead::GenerateCurveSet(double Length, double Radius)
{
	
	std::vector<gp_Pnt> points;
	//根据归一化的点集生成实际坐标集合
	QVector<QVector<double>> pointsXY;
	if (builderInfos[2].PointSet.size() != builderInfos[3].PointSet.size())
		return {};
	const ParaInfo curveInfo = builderInfos[2];
	pointsXY.reserve(curveInfo.PointSet.size());
	for (size_t i = 0; i < curveInfo.PointSet.size(); ++i)
	{
		pointsXY.append({ builderInfos[2].PointSet[i],builderInfos[3].PointSet[i] });
	}
	points.reserve(pointsXY.size());
	if (isSolid)
	{
		for (size_t i = 0; i < pointsXY.size(); ++i)
		{
			double x = pointsXY[i][0] * Length;
			double r = pointsXY[i][1] * Radius;

			points.emplace_back(x, r, 0.0);
		}
		points.emplace_back(pointsXY[pointsXY.size()-1][0] * Length, 0, 0);
	}
	else
	{
		for (size_t i = 0; i < pointsXY.size(); ++i)
		{
			double x = pointsXY[i][0] * Length;
			double r = pointsXY[i][1] * Radius;

			points.emplace_back(x, r, 0.0);
		}
	}
	
	return points;
}


TopoDS_Wire CustomHead::BuildSectionLine(double Length, double Radius)
{
	std::vector<gp_Pnt> curveSet = GenerateCurveSet(Length, Radius); //根据实际点集坐标生成拟合曲线(闭区间) 
	if (curveSet.size() < 2)
		return TopoDS_Wire();
	Handle(TColgp_HArray1OfPnt) points = new TColgp_HArray1OfPnt(1, static_cast<Standard_Integer>(curveSet.size()));
	for (Standard_Integer i = 0; i < static_cast<Standard_Integer>(curveSet.size()); i++)
	{
		points->SetValue(i + 1, curveSet[i]);
	}
	// BSpline 插值
	GeomAPI_Interpolate interpolate(points, Standard_False, 1e-6);
	interpolate.Perform();
	if (!interpolate.IsDone())
		return TopoDS_Wire();
	Handle(Geom_BSplineCurve) curve = interpolate.Curve();
	if (curve.IsNull())
		return TopoDS_Wire();
	//再BSpline曲线上重新采样
	const int numPoints = 1001;
	TColgp_Array1OfPnt poles(1, numPoints);
	Standard_Real first = curve->FirstParameter();
	Standard_Real last = curve->LastParameter();
	for (int i = 0; i < numPoints; i++)
	{
		Standard_Real u = first + (last - first) * static_cast<Standard_Real>(i) / static_cast<Standard_Real>(numPoints - 1);
		gp_Pnt pnt;
		curve->D0(u, pnt);
		poles.SetValue(i + 1, pnt);
	}
	Handle(Geom_BSplineCurve) finalCurve = GeomAPI_PointsToBSpline(poles, 4, 10, GeomAbs_C2, 1e-3);
	if (finalCurve.IsNull())
		return TopoDS_Wire();
	TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(finalCurve);

	if (edge.IsNull())
		return TopoDS_Wire();
	BRepBuilderAPI_MakeWire wire;

	wire.Add(edge);

	if (!wire.IsDone())
		return TopoDS_Wire();


	return wire.Wire();
}