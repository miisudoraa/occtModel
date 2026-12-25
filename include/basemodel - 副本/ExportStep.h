#pragma once
#include "IPartBuilder.h"
class ExportStep : public IPartBuilder
{
public:
	ExportStep();
	~ExportStep();
	bool Build() override { return true; };
	bool Build(TopoDS_Shape externalShape) override;
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(std::vector<ParaInfo> params) override;
	const std::vector<ParaInfo>& Params() const override;
	void setSolid(bool isSoild) override;
	bool getSolid() const override;
private:
	QMap<QString, TopoDS_Shape> m_shape;

	//模型构造参数
	std::vector<ParaInfo> builderInfos;
	bool isSolid = true;
};

