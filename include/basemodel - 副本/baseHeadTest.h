#pragma once
#include "IPartBuilder.h"
#include <map>
#include <string>
class BaseHead : public IPartBuilder
{
public:
	BaseHead(PartType type = Head0);
	~BaseHead();
	bool Build();
	void setPartType(PartType type);
	int BuilderType() const override;
	const QMap<QString, TopoDS_Shape>& Shape() const override;
	void SetParams(std::map<std::string, ParaInfo> params) override;
	const std::map<std::string, ParaInfo>& Params() const override;
	void setSolid(bool isSolid) override;
	bool getSolid() const override;
private:
	void initParams();//参数初始化
	void ParamsByType(PartType type);//按类型进行参数差异化设计
	double RadiusLaw(double i, double headLength, double Radius) const;//半径法则曲线
	std::vector<gp_Pnt> SampleGeneratrix(double headLength, double Radius) const;//按法则采样母线点集
	TopoDS_Edge FitGeneratrix(const std::vector<gp_Pnt>& poles) const;//母线点集拟合为样条边
	TopoDS_Wire BuildSectionLine(double Length, double Radius) const;//单段头母线线框构建
	TopoDS_Wire BuildSectionLine(double headLength, double totalLength, double Radius0, double Radius1) const;//两段头母线线框构建
	TopoDS_Wire BuildSectionLine(QVector<double> X, QVector<double> Y, double Length, double Radius) const;//自定义头母线线框构建
	double GetParam(const char* name, double defaultValue = 0.0) const;//按名字取参数值

private:
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数：按参数名索引，增删参数不再需要维护下标
	std::map<std::string, ParaInfo> builderInfos;
	bool isSolid = false;//头部需区分实体与壳体
	PartType partType;
};
