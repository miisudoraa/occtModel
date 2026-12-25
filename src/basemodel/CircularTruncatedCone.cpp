#include "CircularTruncatedCone.h"

CircularTruncatedCone::CircularTruncatedCone()
{
	builderInfos[QStringLiteral("顶面半径")] = ParaInfo(QStringLiteral("顶面半径"), 20, "mm");
	builderInfos[QStringLiteral("底面半径")] = ParaInfo(QStringLiteral("底面半径"), 50, "mm");
	builderInfos[QStringLiteral("高")] = ParaInfo(QStringLiteral("高"), 100, "mm");
}

CircularTruncatedCone::~CircularTruncatedCone()
{
}
bool CircularTruncatedCone::Build()
{
	m_shape.clear();
	double radiust = builderInfos.value(QStringLiteral("顶面半径")).value;
	double radiusb = builderInfos.value(QStringLiteral("底面半径")).value;
	double height = builderInfos.value(QStringLiteral("高")).value;

	if (radiust < 0.0 || height <= 0.0 || radiusb < 0)
		return false;

	BRepPrimAPI_MakeCone cone = BuildCircularTruncatedCone(height, radiust, radiusb);
	cone.Build();
	if (!cone.IsDone())
		return false;
	TopoDS_Shape shape = cone.Shape();
	gp_Trsf transform;
	gp_Trsf rotTrsf;
	rotTrsf.SetRotation(gp_Ax1(gp_Pnt(0, 0, 0), gp_Dir(0, 1, 0)), -M_PI / 2);
	transform.SetTranslation(gp_Vec(height, 0, 0));
	m_shape.insert(QStringLiteral("CircularTruncatedCone"), BRepBuilderAPI_Transform(shape, transform * rotTrsf).Shape());
	return true;
}

int CircularTruncatedCone::BuilderType() const
{
	return 0x303;
}

const QMap<QString, TopoDS_Shape>& CircularTruncatedCone::Shape() const
{
	return m_shape;
}

void CircularTruncatedCone::SetParams(QMap<QString,ParaInfo> params)
{
	this->builderInfos = params;
}

const QMap<QString,ParaInfo>& CircularTruncatedCone::Params() const
{
	return builderInfos;
}
void CircularTruncatedCone::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool CircularTruncatedCone::getSolid() const
{
	return this->isSolid;
}
BRepPrimAPI_MakeCone CircularTruncatedCone::BuildCircularTruncatedCone(double height, double radiusT, double radiusB) const
{
	//occt内置基础模型
	return BRepPrimAPI_MakeCone(radiusB, radiusT, height);
}