#include "PartBuilderManager.h"
#include <STEPCAFControl_Writer.hxx>
/**
 * @brief 创建基模
 * @param
 * - partName part名
 * - parttype part类型
 * @return modelPartDefinition的指针
 */
std::shared_ptr<modelPartDefinition> PartBuilderManager::createPartDefinition(const QString partName, PartType parttype, TopoDS_Shape shape)
{
	auto partDef = std::make_shared<modelPartDefinition>();
	partDef->name = partName;
	partDef->type = static_cast<int>(parttype);
	partDef->builder = Create(parttype);
	if (!partDef->builder)
	{
		return nullptr;
	}
	if (parttype == Generate_Export)
	{
		if (!partDef->builder->Build(shape))
			return nullptr;
	}
	else
	{
		if (!partDef->builder->Build())
			return nullptr;
	}
	
	partDef->shape = partDef->builder->Shape();
	//partDef->shapeLabel = modelManager->createPartDefinition(*partDef);
	return partDef;
}



/**
 * @brief 创建part
 * @param 指定构建结构体
 * @return part类型对象
 */
std::unique_ptr<IPartBuilder> PartBuilderManager::Create(PartType type)
{
	switch (type)
	{
	case PartType::Head0: return std::make_unique<BaseHead>(Head0);
	case PartType::Head0_2: return std::make_unique<BaseHead>(Head0_2);
	case PartType::Head1: return std::make_unique<BaseHead>(Head1);
	case PartType::Head1_2: return std::make_unique<BaseHead>(Head1_2);
	case PartType::Head2: return std::make_unique<BaseHead>(Head2);
	case PartType::Head2_2: return std::make_unique<BaseHead>(Head2_2);
	case PartType::Head3: return std::make_unique<BaseHead>(Head3);
	case PartType::Head3_2: return std::make_unique<BaseHead>(Head3_2);
	case PartType::Head4: return std::make_unique<BaseHead>(Head4);
	case PartType::Head4_2: return std::make_unique<BaseHead>(Head4_2);
	case PartType::Custom_Head: return std::make_unique<BaseHead>(Custom_Head);
	case PartType::Body1: return std::make_unique<BaseBody>(Body1);
	case PartType::Body2: return std::make_unique<BaseBody>(Body2);
	case PartType::Body3: return std::make_unique<BaseBody>(Body3);
	case PartType::Body4: return std::make_unique<BaseBody>(Body4);
	case PartType::Body5: return std::make_unique<BaseBody>(Body5);
	case PartType::Wing0: return std::make_unique<BaseWing>(Wing0);
	case PartType::Wing1: return std::make_unique<BaseWing>(Wing1);
	case PartType::Wing2: return std::make_unique<BaseWing>(Wing2);
	case PartType::Custom_Wing: return std::make_unique<BaseWing>(Custom_Wing);
	case PartType::CAD_CircularCone: return std::make_unique<CircularCone>();
	case PartType::CAD_CircularTruncatedCone: return std::make_unique<CircularTruncatedCone>();
	case PartType::CAD_Cube: return std::make_unique<Cube>();
	case PartType::CAD_Cylinder: return std::make_unique<Cylinder>();
	case PartType::CAD_HollowCylinder: return std::make_unique<HollowCylinder>();
	case PartType::CAD_Prism: return std::make_unique<Prism>();
	case PartType::CAD_Pyramid: return std::make_unique<Pyramid>();
	case PartType::CAD_Sphere: return std::make_unique<Sphere>();
	case PartType::CAD_SolidEngine: return std::make_unique<SolidEngine>();
	case PartType::CAD_LiquidEngine: return std::make_unique<LiquidEngine>();
	case PartType::BULGE_VCYL: return std::make_unique<Cylinder>(BULGE_VCYL);
	case PartType::BULGE_HCYL: return std::make_unique<Cylinder>(BULGE_HCYL);
	case PartType::BULGE_BLOCK: return std::make_unique<Cube>(BULGE_BLOCK);
	case PartType::Generate_Export: return std::make_unique<ExportStep>();
	case PartType::Tail1: return std::make_unique<BaseTail>(Tail1);
	default: return nullptr;
	}
}


