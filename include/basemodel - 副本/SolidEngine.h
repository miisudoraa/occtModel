#pragma once
#pragma once
#include "IPartBuilder.h"
#include "HollowCylinder.h"
class SolidEngine : public IPartBuilder
{
public:
	SolidEngine();
	~SolidEngine();
	bool Build();
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(std::vector<ParaInfo> params) override;
	const std::vector<ParaInfo>& Params() const override;
	void setSolid(bool isSoild) override;
	bool getSolid() const override;
private:
	TopoDS_Wire BuildSolidEngine(double lFront,
								 double lRear,
								 double lChamber,
								 double rChamber,
								 double rThroat,
								 double areaExport,
								 double lPropellant,
								 double rExcessiveThroat) const;
private:
	//绘制前封头曲线
	TopoDS_Edge drawFrontHead(double major,double minor)const;
	//绘制燃烧室曲线
	TopoDS_Edge drawChamber(double head, double tail, double radius)const;
	//绘制尾喷管
	std::vector<TopoDS_Edge> drawBackHead(double major, double minor, double raduis, double rThroat, double lChamber, double areaExport)const;
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数
	std::vector<ParaInfo> builderInfos;
	bool isSolid = false;
};