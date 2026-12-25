#include "Cube.h"

Cube::Cube()
{
	builderInfos.push_back({ QStringLiteral("Length"),100,"mm" });
	builderInfos.push_back({ QStringLiteral("Width"),100,"mm" });
	builderInfos.push_back({ QStringLiteral("Height"),100,"mm" });
}

Cube::Cube(PartType partType):type(partType)
{
	builderInfos.push_back({ QStringLiteral("Length"),100,"mm" });
	builderInfos.push_back({ QStringLiteral("Width"),100,"mm" });
	builderInfos.push_back({ QStringLiteral("Height"),100,"mm" });
}

Cube::~Cube()
{
}
bool Cube::Build()
{
	m_shape.clear();
	double length = builderInfos[0].value;
	double width = builderInfos[1].value;
	double height = builderInfos[2].value;

	if (length <= 0.0 || height <= 0.0 || width <= 0)
		return false;

	BRepPrimAPI_MakeBox cube = BuildCube(length, width, height);
	cube.Build();
	if (!cube.IsDone())
		return false;
	TopoDS_Shape shape = cube.Shape();
	gp_Trsf trsf;
	trsf.SetTranslation(gp_Vec(0, -height/2, -width / 2));
	if(type == BULGE_BLOCK|| type == BULGE_HCYL|| type == BULGE_VCYL)
		m_shape.insert(QStringLiteral("实体"), BRepBuilderAPI_Transform(shape, trsf).Shape());
	else
		m_shape.insert(QStringLiteral("Cube"), BRepBuilderAPI_Transform(shape, trsf).Shape());
	return true;
}


int Cube::BuilderType() const
{
	return this->type;
}

const QMap<QString, TopoDS_Shape>& Cube::Shape() const
{
	return m_shape;
}

void Cube::SetParams(std::vector<ParaInfo> params)
{
	this->builderInfos = params;
}

const std::vector<ParaInfo>& Cube::Params() const
{
	return builderInfos;
}
void Cube::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool Cube::getSolid() const
{
	return this->isSolid;
}
BRepPrimAPI_MakeBox Cube::BuildCube(double length, double width, double height) const
{
	//occt内置基础模型
	return BRepPrimAPI_MakeBox(length, height, width);
}