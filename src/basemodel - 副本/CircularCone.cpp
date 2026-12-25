#include "CircularCone.h"

CircularCone::CircularCone()
{
	builderInfos.push_back({ QStringLiteral("底面半径"),50,"mm" });
	builderInfos.push_back({ QStringLiteral("高"),100,"mm" });
}

CircularCone::~CircularCone()
{
}
bool CircularCone::Build()
{
	m_shape.clear();
	double radius = builderInfos[0].value;
	double height = builderInfos[1].value;

	if (radius <= 0.0 || height <= 0.0)
		return false;

	BRepPrimAPI_MakeCone cone = BuildCircularCone(height, radius);
	cone.Build();
	if (!cone.IsDone())
		return false;
	TopoDS_Shape shape = cone.Shape();
	gp_Trsf transform;
	gp_Trsf rotTrsf;
	rotTrsf.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,1,0)), -M_PI/2);
	transform.SetTranslation(gp_Vec(height, 0, 0));
	m_shape.insert(QStringLiteral("CircularCone"), BRepBuilderAPI_Transform(shape, transform * rotTrsf).Shape());
	return true;
}

int CircularCone::BuilderType() const
{
	return 0x302;
}

const QMap<QString, TopoDS_Shape>& CircularCone::Shape() const
{
	return m_shape;
}

void CircularCone::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& CircularCone::Params() const
{
	return builderInfos;
}
void CircularCone::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool CircularCone::getSolid() const
{
	return this->isSolid;
}
BRepPrimAPI_MakeCone CircularCone::BuildCircularCone(double height, double radius) const
{
	//occt内置基础模型
	return BRepPrimAPI_MakeCone(radius, 0.0, height);
}
