#include "HollowCylinder.h"
HollowCylinder::HollowCylinder()
{
	builderInfos.push_back({ QStringLiteral("ÍâÔ²°ë¾¶"), 50.0, "mm" });
	builderInfos.push_back({ QStringLiteral("ÄÚÔ²°ë¾¶"), 40.0, "mm" });
	builderInfos.push_back({ QStringLiteral("¸ß"), 100.0, "mm" });
}

HollowCylinder::~HollowCylinder()
{
}
bool HollowCylinder::Build()
{
	m_shape.clear();
	double outerradius = builderInfos[0].value;
	double innerradius = builderInfos[1].value;
	double height = builderInfos[2].value;
	if (outerradius <= 0.0 || innerradius <= 0 || height <= 0)
		return false;
	if (innerradius >= outerradius)
		return false;
	TopoDS_Shape shape = BuildHollowCylinder(outerradius, innerradius, height);
	gp_Trsf transform;
	gp_Trsf rotTrsf;
	rotTrsf.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 1, 0)), -M_PI / 2);
	transform.SetTranslation(gp_Vec(height, 0, 0));
	m_shape.insert(QStringLiteral("HollowCylinder"), BRepBuilderAPI_Transform(shape, transform * rotTrsf).Shape());
	return true;
}

int HollowCylinder::BuilderType() const
{
	return 0x306;
}

const QMap<QString, TopoDS_Shape>& HollowCylinder::Shape() const
{
	return m_shape;
}

void HollowCylinder::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& HollowCylinder::Params() const
{
	return builderInfos;
}
void HollowCylinder::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool HollowCylinder::getSolid() const
{
	return this->isSolid;
}
TopoDS_Shape HollowCylinder::BuildHollowCylinder(double outerRadius, double innerRadius, double height) const
{
	// ÍâÔ²Öù
	TopoDS_Shape outer = BRepPrimAPI_MakeCylinder(outerRadius, height).Shape();

	// ÄÚÔ²Öù
	TopoDS_Shape inner = BRepPrimAPI_MakeCylinder(innerRadius, height).Shape();

	// ²¼¶û²î
	BRepAlgoAPI_Cut cut(outer, inner);
	cut.Build();
	if (!cut.IsDone())
		return TopoDS_Shape();

	return cut.Shape();
}