#pragma once
#include "IPartBuilder.h"
#include <map>
#include <string>
class Sphere : public IPartBuilder
{
public:
	Sphere();
	~Sphere();
	bool Build();
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(QMap<QString,ParaInfo> params) override;
	const QMap<QString,ParaInfo>& Params() const override;
	void setSolid(bool isSoild) override;
	bool getSolid() const override;
private:
	BRepPrimAPI_MakeSphere BuildSphere(double radius) const;
private:
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数
	QMap<QString,ParaInfo> builderInfos;
	bool isSolid = true;
};