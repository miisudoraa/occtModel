#include "Sphere.h"

Sphere::Sphere()
{
	builderInfos[QStringLiteral("°ë¾¶")] = ParaInfo(QStringLiteral("°ë¾¶"), 50, "mm");
}

Sphere::~Sphere()
{
}
bool Sphere::Build()
{
	m_shape.clear();
	double radius = builderInfos.value(QStringLiteral("°ë¾¶")).value;

	if (radius <= 0.0)
		return false;

	BRepPrimAPI_MakeSphere sphere = BuildSphere(radius);
	sphere.Build();
	if (!sphere.IsDone())
		return false;
	m_shape.insert(QStringLiteral("Sphere"), sphere.Shape());
	return true;
}

int Sphere::BuilderType() const
{
	return 0x309;
}

const QMap<QString, TopoDS_Shape>& Sphere::Shape() const
{
	return m_shape;
}

void Sphere::SetParams(QMap<QString,ParaInfo> params)
{
	this->builderInfos = params;
}

const QMap<QString,ParaInfo>& Sphere::Params() const
{
	return builderInfos;
}
void Sphere::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool Sphere::getSolid() const
{
	return this->isSolid;
}
BRepPrimAPI_MakeSphere Sphere::BuildSphere(double radius) const
{
	//occtÄÚÖÃ»ù´¡Ä£ÐÍ
	return BRepPrimAPI_MakeSphere(radius);
}