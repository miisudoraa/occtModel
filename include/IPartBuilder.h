#pragma once
/**
 * @file    IpartBuilder.h
 * @brief   本文件定义了三维模型构造接口
 * @author  xx
 * @date    2026-01-13
 * @version 1.0
 */
//基础几何
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Trsf.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2d.hxx>

#include <gp_Dir.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Elips2d.hxx>
#include <gp_Elips.hxx>
#include <gp_Circ.hxx>
#include <Geom_Circle.hxx>
#include <Geom_Ellipse.hxx>
#include <Geom_TrimmedCurve.hxx>
#include <Geom_BSplineCurve.hxx>
#include <GeomAPI_PointsToBSpline.hxx>


//拓扑数据
#include <TopoDS_Shape.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Edge.hxx>
//拓扑构造
#include <BRepBuilderAPI_MakeEdge.hxx>
#include<BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>


//基础模型
#include <BRepPrimAPI_MakeCone.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepPrimAPI_MakeSphere.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>

//旋转
#include <BRepPrimAPI_MakeRevol.hxx>
//放样
#include <BRepOffsetAPI_ThruSections.hxx>
//布尔差
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
//
#include <BRepOffsetAPI_MakeOffsetShape.hxx>
//导出
#include <STEPControl_Writer.hxx>
#include <Interface_Static.hxx>
//数据结构
#include <vector>
#include <QMap>
#include <QString>
//
//参数
#include "IPartParams.h"
#define PI 3.1415926535


/**
 * @brief IPartBuilder 模型构造接口
 * @description
 * - 每一种零件都有自己的构造器
 * - 所有构造器继承该接口
 */
class IPartBuilder
{
public:
    virtual ~IPartBuilder() = default;

    /**
    * @brief 执行几何构建
    * @param
    * @return true构建成功/false构建失败
    */
    virtual bool Build() = 0;
    /**
    * @brief 外部导入执行几何构建
    * @param
    * @return true构建成功/false构建失败
    */
    virtual bool Build(TopoDS_Shape externalShape) { return false; }
    /**
    * @brief 设置构建类型
	* @param  type 构建类型
    * @return
    */
    virtual void setPartType(PartType type) { return; }
    /**
    * @brief 返回构建类型
    * @param
    * @return 
    * - "BaseBody1"
    * - "BaseWing1"
    */
    virtual int BuilderType() const = 0;
    /**
    * @brief 返回构建的几何形状
    * @param
    * @return Shape
    */
    virtual const QMap<QString, TopoDS_Shape>& Shape() const = 0;
    /**
    * @brief 设置构建参数
    * @param params 参数表
    * @return
    */
    virtual void SetParams(QMap<QString,ParaInfo> params) = 0;
    /**
    * @brief 返回构建参数
    * @param
    * @return vector<ParaInfo>参数表
    */
    virtual const QMap<QString,ParaInfo>& Params() const = 0;
    /**
    * @brief 设置实体
    * @param isSoild true将模型设置成实体/false将模型设置成壳体
    * @return 
    */
	virtual void setSolid(bool isSoild) = 0;
	virtual bool getSolid() const = 0;
	/**
	* @brief 添加气动网格偏移量为生成气动网格实现交叠做准备
	* @param value 网格偏移量
	* @return
	*/
	virtual void setAeroMeshAllowance(double value = 0) { meshAllowance = value; };
protected:
	double meshAllowance = 0.0;
};