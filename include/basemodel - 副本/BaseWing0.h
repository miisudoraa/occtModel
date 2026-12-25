#pragma once
#include "IPartBuilder.h"
#include "BRepTools_WireExplorer.hxx"
#include "BRepBuilderAPI_MakePolygon.hxx"
class BaseWing0 : public IPartBuilder
{
public:
	BaseWing0();
	~BaseWing0();
	bool Build();
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(std::vector<ParaInfo> params) override;
	const std::vector<ParaInfo>& Params() const override;
	void setSolid(bool isSoild) override;
	bool getSolid() const override;
private:
	TopoDS_Wire BuildSectionWire(
		double chord,
		double maxThickLen,
		double thickRatio,
		double xOffset,
		double zOffset) const;

private:
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数
	std::vector<ParaInfo> builderInfos;
	bool isSolid = true;
};

