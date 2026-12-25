#pragma once
#include "IPartBuilder.h"
#include <map>
#include <string>
class Cylinder : public IPartBuilder
{
public:
	Cylinder();
	Cylinder(PartType partType);
	~Cylinder();
	bool Build();
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(QMap<QString,ParaInfo> params) override;
	const QMap<QString,ParaInfo>& Params() const override;
	void setSolid(bool isSoild) override;
	bool getSolid() const override;
private:
	TopoDS_Wire BuildCylinder(double major, double minor, double x) const;
private:
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数
	QMap<QString,ParaInfo> builderInfos;
	int type;
	bool isSolid = true;
};