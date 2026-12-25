#include "ExportStep.h"
ExportStep::ExportStep()
{
}

ExportStep::~ExportStep()
{
}
bool ExportStep::Build(TopoDS_Shape externalShape)
{
	m_shape.clear();
	m_shape.insert(QStringLiteral("Soild"), externalShape);
	return true;
}
int ExportStep::BuilderType() const
{
	return 0x300;
}
const QMap<QString, TopoDS_Shape>& ExportStep::Shape() const
{
	return m_shape;
}

void ExportStep::SetParams(QMap<QString,ParaInfo> params)
{
	this->builderInfos = params;
}

const QMap<QString,ParaInfo>& ExportStep::Params() const
{
	return builderInfos;
}
void ExportStep::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool ExportStep::getSolid() const
{
	return this->isSolid;
}