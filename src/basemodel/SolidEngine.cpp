#include "SolidEngine.h"
#include "Quantity_ColorRGBA.hxx"
#include <STEPCAFControl_Writer.hxx>
#include <ShapeFix_Shape.hxx>
#include <ElCLib.hxx>
SolidEngine::SolidEngine()
{
	builderInfos[QStringLiteral("前封头长度")] = ParaInfo(QStringLiteral("前封头长度"), 30, "mm");
	builderInfos[QStringLiteral("后封头长度")] = ParaInfo(QStringLiteral("后封头长度"), 30, "mm");
	builderInfos[QStringLiteral("燃烧室长度")] = ParaInfo(QStringLiteral("燃烧室长度"), 480, "mm");
	builderInfos[QStringLiteral("燃烧室半径")] = ParaInfo(QStringLiteral("燃烧室半径"), 40, "mm");
	builderInfos[QStringLiteral("喉道半径")] = ParaInfo(QStringLiteral("喉道半径"), 4, "mm");
	builderInfos[QStringLiteral("尾喷管出口面积")] = ParaInfo(QStringLiteral("尾喷管出口面积"), 0.005, "m2");
	builderInfos[QStringLiteral("药长")] = ParaInfo(QStringLiteral("药长"), 400, "mm");
	builderInfos[QStringLiteral("药厚")] = ParaInfo(QStringLiteral("药厚"), 38, "mm");
	builderInfos[QStringLiteral("壳体厚度")] = ParaInfo(QStringLiteral("壳体厚度"), 2, "mm");
	builderInfos[QStringLiteral("尾喷管长度")] = ParaInfo(QStringLiteral("尾喷管长度"), 100, "mm");
	builderInfos[QStringLiteral("喉道过渡半径")] = ParaInfo(QStringLiteral("喉道过渡半径"), 20, "mm");
}

SolidEngine::~SolidEngine()
{
}
bool SolidEngine::Build()
{
	m_shape.clear();
	//构造母线
	TopoDS_Wire generatrix = this->BuildSolidEngine(builderInfos.value(QStringLiteral("前封头长度")).value, builderInfos.value(QStringLiteral("后封头长度")).value, builderInfos.value(QStringLiteral("燃烧室长度")).value,
		builderInfos.value(QStringLiteral("燃烧室半径")).value, builderInfos.value(QStringLiteral("喉道半径")).value, builderInfos.value(QStringLiteral("尾喷管出口面积")).value,
		builderInfos.value(QStringLiteral("尾喷管长度")).value, builderInfos.value(QStringLiteral("喉道过渡半径")).value);
	gp_Ax1 axis(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
	//绕x轴旋转成实体
	BRepPrimAPI_MakeRevol revol(generatrix, axis,  2*M_PI, Standard_True);
	if (!revol.IsDone())
		return false;
	TopoDS_Shape shellShape = revol.Shape();
	//填入装药
	HollowCylinder Propellant = HollowCylinder();
	Propellant.SetParams({ { QStringLiteral("外圆半径"), ParaInfo(QStringLiteral("外圆半径"), builderInfos.value(QStringLiteral("药厚")).value, "mm")},
	{ QStringLiteral("内圆半径"), ParaInfo(QStringLiteral("内圆半径"), builderInfos.value(QStringLiteral("药厚")).value / 4, "mm")},
	{ QStringLiteral("高"), ParaInfo(QStringLiteral("高"), builderInfos.value(QStringLiteral("药长")).value, "mm")} });
	if (!Propellant.Build())
		return false;
	TopoDS_Shape propShape = Propellant.Shape().first();
	gp_Trsf rotateToX;
	rotateToX.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 1, 0)),0);
	BRepBuilderAPI_Transform rotTrsf(propShape, rotateToX, true);
	propShape = rotTrsf.Shape();
	double xOffset = builderInfos.value(QStringLiteral("前封头长度")).value;
	gp_Trsf moveTrsf;
	moveTrsf.SetTranslation(gp_Vec(xOffset, 0, 0));
	BRepBuilderAPI_Transform move(propShape, moveTrsf, true);
	propShape = move.Shape();
	m_shape.insert(QStringLiteral("Engine"), shellShape);
	m_shape.insert(QStringLiteral("Propellant"), propShape);
	return true;
}

int SolidEngine::BuilderType() const
{
	return 0x30A;
}

const QMap<QString, TopoDS_Shape>& SolidEngine::Shape() const
{
	return m_shape;
}

void SolidEngine::SetParams(QMap<QString,ParaInfo> params)
{
	this->builderInfos = params;
}

const QMap<QString,ParaInfo>& SolidEngine::Params() const
{
	return builderInfos;
}
void SolidEngine::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool SolidEngine::getSolid() const
{
	return this->isSolid;
}
TopoDS_Wire SolidEngine::BuildSolidEngine(double lFront,
	double lRear,
	double lChamber,
	double rChamber,
	double rThroat,
	double areaExport,
	double lPropellant,
	double rExcessiveThroat) const
{
	BRepBuilderAPI_MakeWire wire;
	//=============绘制1/4前封头椭圆
	TopoDS_Edge edge = drawFrontHead(lFront, rChamber);
	wire.Add(edge);
	//=============绘制燃烧室
	TopoDS_Edge edge1 = drawChamber(lFront, lFront + (lChamber - lFront - lRear), rChamber);
	wire.Add(edge1);
	//=============绘制尾喷管
	std::vector<TopoDS_Edge> backHeadEdges = drawBackHead(rChamber, lRear, rExcessiveThroat, rThroat, lPropellant, areaExport);
	for (const auto& e : backHeadEdges
		) {
		wire.Add(e);
	}
	return wire.Wire();
}

TopoDS_Edge SolidEngine::drawFrontHead(double major, double minor) const
{
	//=============绘制1/4前封头椭圆
	gp_Ax2 FheadArcAxis;
	Standard_Real FheadMajor, FheadMinor;
	Handle(Geom_Ellipse) FHeadArcGeomEllipse;
	Standard_Real first;
	Standard_Real last;
	if (major >= minor)
	{
		FheadMajor = major;
		FheadMinor = minor;
		FheadArcAxis = gp_Ax2(gp_Pnt(major, 0, 0), gp_Dir(0, 0, 1), gp_Dir(1, 0, 0));
		first = M_PI / 2;
		last = M_PI - 1e-6;
	}
	else
	{
		FheadMajor = minor;
		FheadMinor = major;
		FheadArcAxis = gp_Ax2(gp_Pnt(major, 0, 0), gp_Dir(0, 0, 1), gp_Dir(0, 1, 0));
		first = 0;
		last = M_PI / 2 - 1e-6;
	}
	FHeadArcGeomEllipse = new Geom_Ellipse(FheadArcAxis, FheadMajor, FheadMinor);
	if (FHeadArcGeomEllipse->MajorRadius() != FheadMajor || FHeadArcGeomEllipse->MinorRadius() != FheadMinor) {
		std::cout << "created ellispe's major and minor don't match setting" << std::endl;
		return TopoDS_Edge();
	}
	Handle(Geom_TrimmedCurve) arc = new Geom_TrimmedCurve(FHeadArcGeomEllipse, first, last);
	TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(arc);
	return edge;
}

TopoDS_Edge SolidEngine::drawChamber(double head, double tail,double radius) const
{
	//=============绘制燃烧室
	gp_Pnt chamberhead(head, radius, 0);
	gp_Pnt chambertail(tail, radius, 0);
	TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(chamberhead, chambertail);
	return edge;
}

std::vector<TopoDS_Edge> SolidEngine::drawBackHead(double major, double minor,double raduis,double rThroat,double lPropellant,double areaExport) const
{
	//=============绘制后封头椭圆
	gp_Ax2 bHeadArcAxis;
	Standard_Real bheadMajor, bheadMinor;
	Handle(Geom_Ellipse) bHeadArcGeomEllipse;
	Standard_Real first;
	Standard_Real last;
	bheadMajor = major;
	bheadMinor = minor;
	bHeadArcAxis = gp_Ax2(gp_Pnt(builderInfos.value(QStringLiteral("燃烧室长度")).value - builderInfos.value(QStringLiteral("后封头长度")).value, 0, 0), gp_Dir(0, 0, 1), gp_Dir(0, 1, 0));
	bHeadArcGeomEllipse = new Geom_Ellipse(bHeadArcAxis, bheadMajor, bheadMinor);
	//=============求得切点斜率为tan210°时所在的角度
	double k_world = std::tan(120.0 * M_PI / 180.0);
	double a = bHeadArcGeomEllipse->MajorRadius();
	double b = bHeadArcGeomEllipse->MinorRadius();
	double tan_u = (b / a) * k_world;
	double u = std::atan(tan_u);
	if (u > 0) u -= M_PI;
	if (u < 0) u += 2 * M_PI;
	first = u;
	last = 0;
	if (bHeadArcGeomEllipse->MajorRadius() != bheadMajor || bHeadArcGeomEllipse->MinorRadius() != bheadMinor) {
		std::cout << "created ellispe's major and minor don't match setting" << std::endl;
	}
	Handle(Geom_TrimmedCurve) arcEllipse = new Geom_TrimmedCurve(bHeadArcGeomEllipse, first, last);
	TopoDS_Edge edgeEllipse = BRepBuilderAPI_MakeEdge(arcEllipse);
	//=============获取切点
	gp_Pnt pTangent = arcEllipse->StartPoint();
	//=============构建左侧切线
	gp_Dir dirTangent(std::cos(120.0 * M_PI / 180.0), std::sin(120.0 * M_PI / 180.0), 0.0);
	gp_Lin lineTangent(pTangent, dirTangent);
	//=============计算圆心
	double R = raduis;
	double yc = R+ rThroat; // 固定圆心 Y 坐标
	gp_Vec d(dirTangent);
	gp_Vec n(d.Y(), -d.X(), 0); // 法向量
	n.Normalize();
	double x0 = pTangent.X();
	double y0 = pTangent.Y();
	double nx = n.X();
	double ny = n.Y();

	// 解算圆心 X 坐标
	double xc1 = (R - ny * (yc - y0)) / nx + x0;
	double xc2 = (-R - ny * (yc - y0)) / nx + x0;
	double xc = (xc1 > pTangent.X()) ? xc1 : xc2; // 选择右侧的圆心
	gp_Pnt center(xc, yc, 0);
	std::cout << "Circle Center: (" << center.X() << ", " << center.Y() << ")" << std::endl;
	Standard_Real param_on_line = ElCLib::Parameter(lineTangent, center);
	gp_Pnt P_circle_tan = ElCLib::Value(param_on_line, lineTangent);
	//创建左侧直线
	TopoDS_Edge edgeLine = BRepBuilderAPI_MakeEdge(pTangent, P_circle_tan);
	//==============构建圆
	gp_Ax2 circleAx(center, gp_Dir(0, 0, 1));
	Handle(Geom_Circle) circle = new Geom_Circle(circleAx, R);
	//============= 构建右侧切线
	gp_Pnt P(builderInfos.value(QStringLiteral("燃烧室长度")).value+lPropellant, Sqrt(areaExport/M_PI)*1000, 0.0);
	gp_Vec CP(center, P);
	double d1 = CP.Magnitude();
	if (d1 <= R) {
		std::cerr << "Error: Point P is inside or on the circle!" << std::endl;
		return {};
	}
	gp_Vec u1 = CP;
	u1.Normalize();
	gp_Vec v(-u1.Y(), u1.X(), 0); // 垂直向量

	double h = sqrt(d1 * d1 - R * R);
	double k1 = (R * R) / d1;
	double k2 = (R * h) / d1;
	// 计算两个可能的切点
	gp_Pnt T1 = center.Translated(u1.Multiplied(k1) + v.Multiplied(k2));
	gp_Pnt T2 = center.Translated(u1.Multiplied(k1) - v.Multiplied(k2));
	// 选择下方的切点
	gp_Pnt T = (T1.Y() < T2.Y()) ? T1 : T2;
	std::cout << "Right Tangent Point T: (" << T.X() << ", " << T.Y() << ")" << std::endl;
	TopoDS_Edge edgeRight = BRepBuilderAPI_MakeEdge(T, P);
	//=============剪裁圆弧
	Standard_Real u_c1 = ElCLib::Parameter(circle->Circ(), P_circle_tan);
	Standard_Real u_c2 = ElCLib::Parameter(circle->Circ(), T);
	Handle(Geom_TrimmedCurve) arcCircle = new Geom_TrimmedCurve(circle, u_c1, u_c2);
	// 检查生成的弧起点是否是 P_circle_tan
	if (arcCircle->StartPoint().Distance(P_circle_tan) > 1e-4) {
		arcCircle = new Geom_TrimmedCurve(circle, u_c2, u_c1);
	}
	Standard_Real len = arcCircle->LastParameter() - arcCircle->FirstParameter();
	if (len > M_PI) {
		// 如果长度超过 PI，说明选了大圈，再次交换取小圈
		arcCircle = new Geom_TrimmedCurve(circle, u_c2, u_c1);
		if (arcCircle->StartPoint().Distance(P_circle_tan) > 1e-4) {
			
		}
	}
	if (arcCircle->StartPoint().Distance(P_circle_tan) > 1e-4) {
		// 极端情况兜底：手动指定参数顺序
		if (std::abs(u_c1 - ElCLib::Parameter(circle->Circ(), P_circle_tan)) < 1e-4) 
		{
			arcCircle = new Geom_TrimmedCurve(circle, u_c1, u_c2);
		}
		else 
		{
			arcCircle = new Geom_TrimmedCurve(circle, u_c2, u_c1);
		}
	}
	TopoDS_Edge edgeCircle = BRepBuilderAPI_MakeEdge(arcCircle);
	std::vector<TopoDS_Edge> edges = { edgeEllipse, edgeLine, edgeCircle, edgeRight };
	return edges;
}