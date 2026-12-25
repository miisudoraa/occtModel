#pragma once
#include "IPartBuilder.h"
#include "IPartParams.h"


class BaseBody5 :public IPartBuilder
{
public:
	BaseBody5();
	~BaseBody5();
	bool Build();
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(std::vector<ParaInfo> params) override;
	const std::vector<ParaInfo>& Params() const override;
	void setSolid(bool isSoild) override;
	bool getSolid() const override;
private:
	TopoDS_Wire BuildSectionLine(
		double Length0,
		double Length1,
		double Length2,
		double Length3,
		double Length4,
		double Radius0,
		double Radius1,
		double Radius2,
		double Radius3,
		double Radius4,
		double Radius5) const;
private:
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数
	std::vector<ParaInfo> builderInfos;
	bool isSolid = false;
};

