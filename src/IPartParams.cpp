#include "IPartParams.h"



//获取外部导入的类型
PartType toPartType(const QString& partName)
{
	if (partName.compare("Head_0", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_0", Qt::CaseInsensitive) == 0)
		return Head0;
	else if (partName.compare("Head_0_2", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_0_2", Qt::CaseInsensitive) == 0)
		return Head0_2;
	else if (partName.compare("Head_1", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_1", Qt::CaseInsensitive) == 0)
		return Head1;
	else if (partName.compare("Head_1_2", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_1_2", Qt::CaseInsensitive) == 0)
		return Head1_2;
	else if (partName.compare("Head_2", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_2", Qt::CaseInsensitive) == 0)
		return Head2;
	else if (partName.compare("Head_2_2", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_2_2", Qt::CaseInsensitive) == 0)
		return Head2_2;
	else if (partName.compare("Head_3", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_3", Qt::CaseInsensitive) == 0)
		return Head3;
	else if (partName.compare("Head_3_2", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_3_2", Qt::CaseInsensitive) == 0)
		return Head3_2;
	else if (partName.compare("Head_4", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_4", Qt::CaseInsensitive) == 0)
		return Head4;
	else if (partName.compare("Head_4_2", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_4_2", Qt::CaseInsensitive) == 0)
		return Head4_2;
	else if (partName.compare("Head_5", Qt::CaseInsensitive) == 0 || partName.compare("PART_Head_5", Qt::CaseInsensitive) == 0)
		return Custom_Head;
	else if (partName.compare("Body_1", Qt::CaseInsensitive) == 0 || partName.compare("PART_Body_1", Qt::CaseInsensitive) == 0)
		return Body1;
	else if (partName.compare("Body_2", Qt::CaseInsensitive) == 0 || partName.compare("PART_Body_2", Qt::CaseInsensitive) == 0)
		return Body2;
	else if (partName.compare("Body_3", Qt::CaseInsensitive) == 0 || partName.compare("PART_Body_3", Qt::CaseInsensitive) == 0)
		return Body3;
	else if (partName.compare("Body_4", Qt::CaseInsensitive) == 0 || partName.compare("PART_Body_4", Qt::CaseInsensitive) == 0)
		return Body4;
	else if (partName.compare("Body_5", Qt::CaseInsensitive) == 0 || partName.compare("PART_Body_5", Qt::CaseInsensitive) == 0)
		return Body5;
	else if (partName.compare("Wing_0", Qt::CaseInsensitive) == 0 || partName.compare("PART_Wing_0", Qt::CaseInsensitive) == 0)
		return Wing0;
	else if (partName.compare("Wing_1", Qt::CaseInsensitive) == 0 || partName.compare("PART_Wing_1", Qt::CaseInsensitive) == 0)
		return Wing1;
	else if (partName.compare("Wing_2", Qt::CaseInsensitive) == 0 || partName.compare("PART_Wing_2", Qt::CaseInsensitive) == 0)
		return Wing2;
	else if (partName.compare("Wing_3", Qt::CaseInsensitive) == 0 || partName.compare("PART_Wing_3", Qt::CaseInsensitive) == 0)
		return Custom_Wing;
	else if (partName.compare("CircularCone", Qt::CaseInsensitive) == 0 || partName.compare("PART_CircularCone", Qt::CaseInsensitive) == 0)
		return CAD_CircularCone;
	else if (partName.compare("CircularTruncatedCone", Qt::CaseInsensitive) == 0 || partName.compare("PART_CircularTruncatedCone", Qt::CaseInsensitive) == 0)
		return CAD_CircularTruncatedCone;
	else if (partName.compare("Cube", Qt::CaseInsensitive) == 0 || partName.compare("PART_Cube", Qt::CaseInsensitive) == 0)
		return CAD_Cube;
	else if (partName.compare("Cylinder", Qt::CaseInsensitive) == 0 || partName.compare("PART_Cylinder", Qt::CaseInsensitive) == 0)
		return CAD_Cylinder;
	else if (partName.compare("HollowCylinder", Qt::CaseInsensitive) == 0 || partName.compare("PART_HollowCylinder", Qt::CaseInsensitive) == 0)
		return CAD_HollowCylinder;
	else if (partName.compare("Prism", Qt::CaseInsensitive) == 0 || partName.compare("PART_Prism", Qt::CaseInsensitive) == 0)
		return CAD_Prism;
	else if (partName.compare("Pyramid", Qt::CaseInsensitive) == 0 || partName.compare("PART_Pyramid", Qt::CaseInsensitive) == 0)
		return CAD_Pyramid;
	else if (partName.compare("Sphere", Qt::CaseInsensitive) == 0 || partName.compare("PART_Sphere", Qt::CaseInsensitive) == 0)
		return CAD_Sphere;
	else if (partName.compare("SolidEngine", Qt::CaseInsensitive) == 0 || partName.compare("ENGINE_SolidEngine", Qt::CaseInsensitive) == 0)
		return CAD_SolidEngine;
	else if (partName.compare("LiquidEngine", Qt::CaseInsensitive) == 0 || partName.compare("ENGINE_LiquidEngine", Qt::CaseInsensitive) == 0)
		return CAD_LiquidEngine;
	else if (partName.compare("Bulge_VCYL", Qt::CaseInsensitive) == 0 || partName.compare("PART_Bulge_VCYL", Qt::CaseInsensitive) == 0)
		return BULGE_VCYL;
	else if (partName.compare("Bulge_HCYL", Qt::CaseInsensitive) == 0 || partName.compare("PART_Bulge_HCYL", Qt::CaseInsensitive) == 0)
		return BULGE_HCYL;
	else if (partName.compare("Bulge_BLOCK", Qt::CaseInsensitive) == 0 || partName.compare("PART_Bulge_BLOCK", Qt::CaseInsensitive) == 0)
		return BULGE_BLOCK;
	else if (partName.compare("Tail_1", Qt::CaseInsensitive) == 0 || partName.compare("PART_Tail_1", Qt::CaseInsensitive) == 0)
		return Tail1;
	else
		return Generate_Export;
}
//定义模型导出类型
QString PartTypeToString(PartType type)
{
	switch (type)
	{
	case PartType::Head0:           return "Head_0";
	case PartType::Head0_2:         return "Head_0_2";
	case PartType::Head1:           return "Head_1";
	case PartType::Head1_2:         return "Head_1_2";
	case PartType::Head2:           return "Head_2";
	case PartType::Head2_2:         return "Head_2_2";
	case PartType::Head3:           return "Head_3";
	case PartType::Head3_2:         return "Head_3_2";
	case PartType::Head4:           return "Head_4";
	case PartType::Head4_2:         return "Head_4_2";
	case PartType::Custom_Head:     return "Custom_Head";
	case PartType::Body1:           return "Body_1";;
	case PartType::Body2:           return "Body_2";;
	case PartType::Body3:           return "Body_3";;
	case PartType::Body4:           return "Body_4";;
	case PartType::Body5:           return "Body_5";;
	case PartType::Wing0:           return "Wing_0";
	case PartType::Wing1:           return "Wing_1";
	case PartType::Wing2:           return "Wing_2";
	case PartType::Custom_Wing:           return "Custom_Wing";
	case CAD_CircularCone:          return "CircularCone";
	case CAD_CircularTruncatedCone: return "CircularTruncatedCone";
	case CAD_Cube:                  return "Cube";
	case CAD_Cylinder:              return "Cylinder";
	case CAD_HollowCylinder:        return "HollowCylinder";
	case CAD_Prism:                 return "Prism";
	case CAD_Pyramid:               return "Pyramid";
	case CAD_Sphere:                return "Sphere";
	case CAD_SolidEngine:            return "SolidEngine";
	case CAD_LiquidEngine:            return "LiquidEngine";
	case BULGE_VCYL:            return "Bulge_VCYL";
	case BULGE_HCYL:            return "Bulge_HCYL";
	case BULGE_BLOCK:            return "Bulge_BLOCK";
	case PartType::Tail1:           return "Tail_1";
	default:                        return "Generate_Export";
	}
}