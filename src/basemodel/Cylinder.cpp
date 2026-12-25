#include "Cylinder.h"
Cylinder::Cylinder()
{
	this->type = CAD_Cylinder;
	builderInfos["Width"] = ParaInfo("Width", 50, "mm");
	builderInfos["Length"] = ParaInfo("Length", 50, "mm");
	builderInfos["Height"] = ParaInfo("Height", 100, "mm");
}
Cylinder::Cylinder(PartType partType):type(partType)
{
	builderInfos["Width"] = ParaInfo("Width", 50, "mm");
	builderInfos["Length"] = ParaInfo("Length", 50, "mm");
	builderInfos["Height"] = ParaInfo("Height", 100, "mm");
}
Cylinder::~Cylinder()
{
}
bool Cylinder::Build()
{
	m_shape.clear();
	//底面截面
	TopoDS_Wire bottomWire;
	TopoDS_Wire topWire;
	if (type == BULGE_HCYL || type == CAD_Cylinder)
	{
		bottomWire = BuildCylinder(builderInfos.value("Width").value/2, builderInfos.value("Height").value/2, 0);
		topWire = BuildCylinder(builderInfos.value("Width").value/2, builderInfos.value("Height").value/2, builderInfos.value("Length").value);
	}
	else if (type == BULGE_VCYL)
	{
		bottomWire = BuildCylinder(builderInfos.value("Width").value/2, builderInfos.value("Length").value/2, -builderInfos.value("Height").value/2);
		topWire = BuildCylinder(builderInfos.value("Width").value/2, builderInfos.value("Length").value/2, builderInfos.value("Height").value/2);
	}
	TopoDS_Shape buildShape;
	BRepOffsetAPI_ThruSections loft(Standard_True, Standard_True, 1.0e-6);
	loft.AddWire(bottomWire);
	loft.AddWire(topWire);
	loft.Build();
	if (!loft.IsDone())
		return false;
	buildShape = loft.Shape();
	if (type == BULGE_BLOCK || type == BULGE_HCYL || type == BULGE_VCYL)
		m_shape.insert(QStringLiteral("实体"), buildShape);
	else
		m_shape.insert(QStringLiteral("Cylinder"), buildShape);
	
	return true;
}


int Cylinder::BuilderType() const
{
	return this->type;
}

const QMap<QString, TopoDS_Shape>& Cylinder::Shape() const
{
	return m_shape;
}

void Cylinder::SetParams(QMap<QString,ParaInfo> params)
{
	this->builderInfos = params;
}

const QMap<QString,ParaInfo>& Cylinder::Params() const
{
	return builderInfos;
}
void Cylinder::setSolid(bool isSoild)
{
	this->isSolid = isSoild;
}

bool Cylinder::getSolid() const
{
	return this->isSolid;
}
TopoDS_Wire Cylinder::BuildCylinder(double major, double minor, double x) const
{
	//椭圆绘制
	if (minor <= 0.0 || major <= 0.0)
		return TopoDS_Wire();
	//长短轴判断
	bool isminbigmaj = false;
	double radiusZ = major;
	double radiusY = minor;
	if (minor > major)
	{
		radiusZ = minor;
		radiusY = major;
		isminbigmaj = true;
	}
	gp_Ax2 ellipseAxis;
	if (type == BULGE_HCYL || type == CAD_Cylinder)
	{
		gp_Pnt center(x, 0.0, 0.0);
		if(isminbigmaj)
			ellipseAxis = gp_Ax2(center, gp_Dir(1, 0, 0), gp_Dir(0, 1, 0));
		else
			ellipseAxis = gp_Ax2(center, gp_Dir(1, 0, 0), gp_Dir(0, 0, 1));
	}
	else if(type == BULGE_VCYL)
	{
		gp_Pnt center(0.0, x, 0.0);
		if (isminbigmaj)
			ellipseAxis = gp_Ax2(center, gp_Dir(0, 1, 0), gp_Dir(1, 0, 0));
		else
			ellipseAxis = gp_Ax2(center, gp_Dir(0, 1, 0), gp_Dir(0, 0, 1));
	}
	
	double majorRadius = std::max(radiusY, radiusZ);
	double minorRadius = std::min(radiusY, radiusZ);
	gp_Elips ellipse(ellipseAxis, majorRadius, minorRadius);

	TopoDS_Edge edge = BRepBuilderAPI_MakeEdge(ellipse);
	TopoDS_Wire wire = BRepBuilderAPI_MakeWire(edge);
	return wire;
}