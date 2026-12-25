#include "Pyramid.h"

Pyramid::Pyramid()
{
	builderInfos[QStringLiteral("棱数")] = ParaInfo(QStringLiteral("棱数"), 5, "");
	builderInfos[QStringLiteral("底面外接圆半径")] = ParaInfo(QStringLiteral("底面外接圆半径"), 40.0, "mm");
	builderInfos[QStringLiteral("高")] = ParaInfo(QStringLiteral("高"), 100.0, "mm");
}

Pyramid::~Pyramid()
{
}
bool Pyramid::Build()
{
	m_shape.clear();
	int sides = static_cast<int>(builderInfos.value(QStringLiteral("棱数")).value);
	double rB = builderInfos.value(QStringLiteral("底面外接圆半径")).value;
	double h = builderInfos.value(QStringLiteral("高")).value;
	if (sides < 3 || rB <= 0 || h <= 0)
		return false;
	TopoDS_Wire bottomwire = BuildSectionWire(sides, rB, h);
	//放样
	BRepOffsetAPI_ThruSections loft(
		Standard_True,   // solid
		Standard_False,  // ruled
		1.0e-6);
	gp_Pnt apex(0, 0, 0);
	TopoDS_Vertex apexVtx = BRepBuilderAPI_MakeVertex(apex);
	loft.AddWire(bottomwire);
	loft.AddVertex(apexVtx);
	loft.Build();
	if (!loft.IsDone())
		return false;
	m_shape.insert(QStringLiteral("Pyramid"), loft.Shape());
	return true;
}
int Pyramid::BuilderType() const
{
	return 0x308;
}

const QMap<QString, TopoDS_Shape>& Pyramid::Shape() const
{
	return m_shape;
}

void Pyramid::SetParams(QMap<QString,ParaInfo> params)
{
	this->builderInfos = params;
}

const QMap<QString,ParaInfo>& Pyramid::Params() const
{
	return builderInfos;
}
void Pyramid::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool Pyramid::getSolid() const
{
	return this->isSolid;
}
TopoDS_Wire Pyramid::BuildSectionWire(int count, double radius, double height) const
{
	BRepBuilderAPI_MakeWire wire;
	std::vector<gp_Pnt> points;
	for (int i = 0; i < count; ++i)
	{
		double angle = 2.0 * PI * i / count;
		double z = radius * std::cos(angle);
		double y = radius * std::sin(angle);
		points.emplace_back(height, y, z);
	}
	for (int i = 0; i < count; ++i)
	{
		const gp_Pnt& p1 = points[i];
		const gp_Pnt& p2 = points[(i + 1) % count];
		wire.Add(BRepBuilderAPI_MakeEdge(p1, p2));
	}
	return wire;
}

