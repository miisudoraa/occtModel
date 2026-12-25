#pragma once
/**
 * @file    ModelManager.h
 * @brief   本文件定义了 ModelManager 类，用于管理三维模型的层次结构，包括定义层、装配层和实例层。
 * @author  xx
 * @date    2026-01-18
 * @version 1.1
 * @update 修改装配结构
 */
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XCAFDoc_ColorTool.hxx>
#include <Quantity_Color.hxx>
#include <XCAFDoc_ColorType.hxx>
#include <TDocStd_Document.hxx>
#include <XCAFApp_Application.hxx>
#include <TDF_Transaction.hxx>
#include <TDataStd_Name.hxx>
#include <TCollection_ExtendedString.hxx>
#include <memory>
#include <QMap>
#include <QString>
#include "IPartParams.h"
#include "IPartBuilder.h"

class ModelManager
{
public:
    ModelManager();

    //创建part定义
    TDF_Label createPartDefinition(modelPartDefinition& def);
    //创建装配体定义
    TDF_Label createAssemblyDefinition(const QString& name);
    //创建装配体
    TDF_Label createRootAssembly(const TDF_Label& asmDef);
    //创建装配实例
    TDF_Label createSubAssemblyInstance(const TDF_Label& parentInst, const TDF_Label& subAsmDef, const QString& name, const TopLoc_Location& loc);

    //添加装配实例
    TDF_Label addInstance(const TDF_Label& assembly,modelPartInstance& instance);
    //重建xcaf文档
    void resetModelManager();
    //返回文档
    Handle(TDocStd_Document) document() const { return m_doc; }
	//返回 ShapeTool
    Handle(XCAFDoc_ShapeTool) shapeTool() const { return m_shapeTool; }
    //返回 ColorTool
    Handle(XCAFDoc_ColorTool) colorTool() const { return m_colorTool; }
private:
    Handle(TDocStd_Document)      m_doc;
    Handle(XCAFDoc_ShapeTool)     m_shapeTool;
    Handle(XCAFDoc_ColorTool)     m_colorTool;
};

