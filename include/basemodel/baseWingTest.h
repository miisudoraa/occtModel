#pragma once
#pragma once
#include "IPartBuilder.h"
#include <map>
#include <string>
class BaseWing : public IPartBuilder
{
public:
	BaseWing(PartType type = Wing0);
	~BaseWing();
	bool Build();
	void setPartType(PartType type) override;
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(QMap<QString,ParaInfo> params) override;
	const QMap<QString,ParaInfo>& Params() const override;
	void setSolid(bool isSolid) override;
	bool getSolid() const override;
private:
	void initParams();//参数初始化
	void ParamsByType(PartType type);//按类型进行参数差异化设计
	TopoDS_Wire BuildSectionWire(double chord,double maxThickLen,double thickRatio,double xOffset,double zOffset) const;//规则形状截面线框构建
	TopoDS_Wire BuildSectionWire(QVector<double> X, QVector<double> Y, double chord, double dx, double dz) const; //曲线形状截面线框构建
	TopoDS_Shape shapeForCut(const double chord,const TopoDS_Wire& rootChordWire,QVector<double> X,QVector<double> Z);
private:
	//翼面特殊设计函数
	TopoDS_Shape addRotateShaft(TopoDS_Shape& wingShape);
	TopoDS_Shape wingCut(TopoDS_Shape& wingShape, const TopoDS_Wire& rootChordWire);

private:
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数：按参数名索引，增删参数不再需要维护下标
	QMap<QString,ParaInfo> builderInfos;
	bool isSolid = true;//翼面固定实体
	PartType partType;
};