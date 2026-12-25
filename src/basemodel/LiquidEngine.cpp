#include "LiquidEngine.h"
#include "Quantity_ColorRGBA.hxx"
#include <STEPCAFControl_Writer.hxx>
#include <ShapeFix_Shape.hxx>
#include <ElCLib.hxx>
LiquidEngine::LiquidEngine()
{
	builderInfos[QStringLiteral("发动机框架高")] = ParaInfo(QStringLiteral("发动机框架高"), 1000, "mm");
	builderInfos[QStringLiteral("发动机喷管长度")] = ParaInfo(QStringLiteral("发动机喷管长度"), 1000, "mm");
	builderInfos[QStringLiteral("发动机系统长度")] = ParaInfo(QStringLiteral("发动机系统长度"), 1000, "mm");
	builderInfos[QStringLiteral("发动机喷管出口半径")] = ParaInfo(QStringLiteral("发动机喷管出口半径"), 500, "mm");
	builderInfos[QStringLiteral("发动机喉道半径")] = ParaInfo(QStringLiteral("发动机喉道半径"), 150, "mm");
	builderInfos[QStringLiteral("列阵半径")] = ParaInfo(QStringLiteral("列阵半径"), 1000, "m2");
	builderInfos[QStringLiteral("发动机框架顶部半径")] = ParaInfo(QStringLiteral("发动机框架顶部半径"), 2000, "mm");
	builderInfos[QStringLiteral("发动机系统半径")] = ParaInfo(QStringLiteral("发动机系统半径"), 300, "mm");
	builderInfos[QStringLiteral("发动机数量")] = ParaInfo(QStringLiteral("发动机数量"), 4, "");
	builderInfos[QStringLiteral("发动机框架底部半径")] = ParaInfo(QStringLiteral("发动机框架底部半径"), 1000, "mm");
}

LiquidEngine::~LiquidEngine()
{
}
bool LiquidEngine::Build()
{
	m_shape.clear();
	//发动机框架
	BaseBody frame = BaseBody(Body1);
	frame.SetParams({ {"Length1", ParaInfo("Length1", builderInfos.value(QStringLiteral("发动机框架高")).value, "mm")},
	{"Radius0", ParaInfo("Radius0", builderInfos.value(QStringLiteral("发动机框架顶部半径")).value, "mm")},
	{"Radius1", ParaInfo("Radius1", builderInfos.value(QStringLiteral("发动机框架底部半径")).value, "mm")} });
	frame.Build();
	TopoDS_Shape frameShape = frame.Shape().first();
	

	
	//喷管
	std::vector<TopoDS_Shape> nozzleShapes;
	for (int i = 0; i < builderInfos.value(QStringLiteral("发动机数量")).value; i++)
	{
		TopoDS_Wire generatrix = BuildLiquidEngine(builderInfos.value(QStringLiteral("发动机系统长度")).value, builderInfos.value(QStringLiteral("发动机喷管长度")).value, builderInfos.value(QStringLiteral("发动机喷管出口半径")).value, builderInfos.value(QStringLiteral("发动机喉道半径")).value, builderInfos.value(QStringLiteral("发动机系统半径")).value);
		gp_Ax1 axis(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
		BRepPrimAPI_MakeRevol revol(generatrix, axis, 2.0 * M_PI, Standard_True);
		TopoDS_Shape nozzleShape = revol.Shape();
		double angle = (360.0 / builderInfos.value(QStringLiteral("发动机数量")).value) * i;
		gp_Trsf positionTrsf;
		double zOffset = builderInfos.value(QStringLiteral("列阵半径")).value * sin(angle/180*M_PI);
		double yOffset = builderInfos.value(QStringLiteral("列阵半径")).value * cos(angle / 180 * M_PI);
		positionTrsf.SetTranslation(gp_Vec(0, yOffset, zOffset));
		BRepBuilderAPI_Transform move(nozzleShape, positionTrsf, true);
		nozzleShape = move.Shape();
		nozzleShapes.push_back(nozzleShape);
	}
	TopoDS_Compound assembly1;
	BRep_Builder builder;
	builder.MakeCompound(assembly1);
	builder.Add(assembly1, frameShape);     // 壳体
	for (int i = 0; i < nozzleShapes.size(); i++)// 装药
	{
		builder.Add(assembly1, nozzleShapes[i]);
	}
	m_shape.insert("Engine",assembly1);
	return true;
}

int LiquidEngine::BuilderType() const
{
	return 0x30B;
}

const QMap<QString, TopoDS_Shape>& LiquidEngine::Shape() const
{
	return m_shape;
}

void LiquidEngine::SetParams(QMap<QString,ParaInfo> params)
{
	this->builderInfos = params;
}

const QMap<QString,ParaInfo>& LiquidEngine::Params() const
{
	return builderInfos;
}
void LiquidEngine::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool LiquidEngine::getSolid() const
{
	return this->isSolid;
}
TopoDS_Wire LiquidEngine::BuildLiquidEngine(double systemLen,double nozzleLen,double exportRad,double throatRad,double systemRad) const
{
	//发动机系统控制点
	gp_Pnt systemStartP(builderInfos.value(QStringLiteral("发动机框架高")).value, systemRad,0);
	gp_Pnt systemTempP(builderInfos.value(QStringLiteral("发动机框架高")).value+systemLen,systemRad,0);
	gp_Pnt systemEndP(builderInfos.value(QStringLiteral("发动机框架高")).value + systemLen, throatRad,0);
	//发动机喷管控制点
	gp_Pnt nozzleStartP(builderInfos.value(QStringLiteral("发动机框架高")).value + systemLen, throatRad, 0);
	gp_Pnt nozzleEndP(builderInfos.value(QStringLiteral("发动机框架高")).value + systemLen+ nozzleLen, exportRad,0);

	TopoDS_Edge edge1 = BRepBuilderAPI_MakeEdge(systemStartP, systemTempP);
	TopoDS_Edge edge2 = BRepBuilderAPI_MakeEdge(systemTempP, systemEndP);
	TopoDS_Edge edge3 = BRepBuilderAPI_MakeEdge(nozzleStartP, nozzleEndP);
	BRepBuilderAPI_MakeWire wire;
	wire.Add(edge1);
	wire.Add(edge2);
	wire.Add(edge3);
	return wire.Wire();
}
