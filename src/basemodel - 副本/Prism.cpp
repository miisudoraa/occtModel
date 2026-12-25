#include "Prism.h"

Prism::Prism()
{
	builderInfos.push_back({ QStringLiteral("棱数"), 5, "" });
	builderInfos.push_back({ QStringLiteral("底面外接圆半径"), 50, "mm" });
	builderInfos.push_back({ QStringLiteral("顶面外接圆半径"), 30, "mm" });
	builderInfos.push_back({ QStringLiteral("高"), 100.0, "mm" });
}

Prism::~Prism()
{
}
bool Prism::Build()
{
	m_shape.clear();
	int sides = static_cast<int>(builderInfos[0].value);
	double rB = builderInfos[1].value;
	double rT = builderInfos[2].value;
	double h = builderInfos[3].value;
	if (sides < 3 || rB <= 0 || rT <= 0 || h <= 0)
		return false;
	TopoDS_Wire topwire = BuildSectionWire(sides, rT, 0);
	TopoDS_Wire bottomwire = BuildSectionWire(sides, rB, h);
	//放样
	BRepOffsetAPI_ThruSections loft(
		Standard_True,   // solid
		Standard_False,  // ruled
		1.0e-6);
	loft.AddWire(topwire);
	loft.AddWire(bottomwire);
	loft.Build();
	if (!loft.IsDone())
		return false;
	m_shape.insert(QStringLiteral("Prism"), loft.Shape());
	return true;
}
int Prism::BuilderType() const
{
	return 0x307;
}

const QMap<QString, TopoDS_Shape>& Prism::Shape() const
{
	return m_shape;
}

void Prism::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& Prism::Params() const
{
	return builderInfos;
}
void Prism::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool Prism::getSolid() const
{
	return this->isSolid;
}
TopoDS_Wire Prism::BuildSectionWire(int count, double radius, double height) const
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
