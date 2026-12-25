#pragma once
#include "IPartBuilder.h"
#include <map>
#include <string>
class BaseBody : public IPartBuilder
{
public:
	BaseBody(PartType type = Body1);
	~BaseBody();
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
	std::vector<gp_Pnt> BuildSectionPoints() const;//按类型生成母线点集
	TopoDS_Wire ConnectPoints(const std::vector<gp_Pnt>& points, bool closed) const;//点集连成母线线框
	double GetParam(const char* name, double defaultValue = 0.0) const;//按名字取参数值

private:
	QMap<QString, TopoDS_Shape> m_shape;
	//模型构造参数：按参数名索引，增删参数不再需要维护下标
	std::map<std::string, ParaInfo> builderInfos;
	bool isSolid = false;//身部需区分实体与壳体
	PartType partType;
};
