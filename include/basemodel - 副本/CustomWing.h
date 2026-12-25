#pragma once
#pragma once
#include "IPartBuilder.h"
#include "BRepTools_WireExplorer.hxx"
#include "BRepBuilderAPI_MakePolygon.hxx"
class CustomWing : public IPartBuilder
{
public:
	CustomWing();
	~CustomWing();
	bool Build();
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(std::vector<ParaInfo> params) override;
	const std::vector<ParaInfo>& Params() const override;
	void setSolid(bool isSoild) override;
	bool getSolid() const override;
private:
	TopoDS_Wire BuildSectionWire(QVector<double> X, QVector<double> Y, double chord, double dx, double dy) const;
private:
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数
	std::vector<ParaInfo> builderInfos;
	bool isSolid = true;
};

