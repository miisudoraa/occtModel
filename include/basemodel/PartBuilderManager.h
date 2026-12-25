#pragma once
/**
 * @file    PartBuilderManager.h
 * @brief   本文件为基础模型构建工厂
 * @author  xx
 * @date    2026-01-19
 * @version 1.0
 * @Des
 * - 作为内部基模创建工厂使用，根据类型创建基模
 */
#include "CircularCone.h"
#include "CircularTruncatedCone.h"
#include "Cube.h"
#include "Cylinder.h"
#include "HollowCylinder.h"
#include "Prism.h"
#include "Pyramid.h"
#include "Sphere.h"
#include "SolidEngine.h"
#include "LiquidEngine.h"
#include "ExportStep.h"
#include "baseHeadTest.h"
#include "baseBodyTest.h"
#include "baseWingTest.h"
#include "baseTail.h"
#include "IPartParams.h"
#include "ModelManager.h"
#include <unordered_map>
#include <string>
class PartBuilderManager
{
public:
	static PartBuilderManager& Instance()
	{
		static PartBuilderManager instance;
		return instance;
	}
	//基础模型创建
	std::shared_ptr<modelPartDefinition> createPartDefinition(const QString partName, PartType parttype, TopoDS_Shape shape = TopoDS_Shape());
private:
	std::unique_ptr<IPartBuilder> Create(PartType type);
private:
	PartBuilderManager() = default;
	~PartBuilderManager() = default;
	PartBuilderManager(const PartBuilderManager&) = delete;
	PartBuilderManager& operator=(const PartBuilderManager&) = delete;
};

