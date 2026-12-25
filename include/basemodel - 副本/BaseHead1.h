#pragma once
#include "IPartBuilder.h"

class BaseHead1 : public IPartBuilder
{
public:
	BaseHead1();
	~BaseHead1();
	bool Build();
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(std::vector<ParaInfo> params) override;
	const std::vector<ParaInfo>& Params() const override;
	void setSolid(bool isSoild) override;
	bool getSolid() const override;
private:
	std::vector<double> GenerateRadiusSet(double Radius);
	TopoDS_Wire BuildSectionLine(double Length,double Radius, double index);
private:
	std::vector<double> radiusSet;//半径集合
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数
	std::vector<ParaInfo> builderInfos;
	bool isSolid = false;
};

