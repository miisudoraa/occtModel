#pragma once
/**
 * @file    IpartParams.h
 * @brief   本文件定义了三维模型管理所需结构体
 * @author  xx
 * @date    2026-01-16
 * @version 1.1
 * @updata 
 * - 2026-1-16 补充modelVisualInstance同步位置，可视化，脏标记等内容
 * - 重写位置参数、可视化参数的操作运算符
 */

#include "cadmodel_global.h"
#include <iostream>
#include <vector>
#include <memory>
#include <TopoDS_Shape.hxx>
#include <QString>
#include <QMap>
#include <QVector>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <XCAFDoc_ColorTool.hxx>

class vtkInformationStringKey;
#define PI 3.1415926535
enum CADMODEL_LIB_EXPORT PartType
{
	Default = 0,
	Head0 = 0x001,
	Head0_2,
	Head1,
	Head1_2,
	Head2,
	Head2_2,
	Head3,
	Head3_2,
	Head4,
	Head4_2,
	Custom_Head,
	Body1 = 0x101,
	Body2,
	Body3,
	Body4,
	Body5,
	Wing0 = 0x201,
	Wing1,
	Wing2,
	Custom_Wing,
	Generate_Export = 0x300,
	CAD_CircularCone = 0x301,
	CAD_CircularTruncatedCone = 0x302,
	CAD_Cube = 0x303,
	CAD_Cylinder = 0x304,
	CAD_HollowCylinder = 0x305,
	CAD_Prism = 0x306,
	CAD_Pyramid = 0x307,
	CAD_Sphere = 0x308,
	CAD_SolidEngine = 0x309,
	CAD_LiquidEngine = 0x30A,
	BULGE_VCYL = 0x401,
	BULGE_HCYL = 0x402,
	BULGE_BLOCK = 0x403,
	Tail1 = 0x501,
};

extern PartType toPartType(const QString& partName);
extern  QString PartTypeToString(PartType type);

/*==================================================================*/
//模型位姿参数 
struct modelPositionParams
{
	modelPositionParams(double x = 0, double y = 0, double z = 0, double alpha = 0, double gamma = 0, double beta = 0) {
		Xo = 0.0;
		Yo = 0.0;
		Zo = 0.0;
		Alpha = 0.0;
		Gamma = 0.0;
		Beta = 0.0;
	}
	double Xo;//参考点x 
	double Yo;//参考点y 
	double Zo;//参考点z 
	double Alpha;//绕X轴旋转角度 
	double Beta;//绕Y轴旋转角度 
	double Gamma;//绕Z轴旋转角度 
	bool operator==(const modelPositionParams& rhs) const
	{
		return Xo == rhs.Xo && Yo == rhs.Yo && Zo == rhs.Zo &&
			Alpha == rhs.Alpha && Beta == rhs.Beta && Gamma == rhs.Gamma;
	}
	bool operator!=(const modelPositionParams& rhs) const
	{
		return !(*this == rhs);
	}
};
//模型可视化参数
struct  modelVisualParams
{
	modelVisualParams(bool isVisible = true, double r = 1, double g = 1, double b = 1, double opacity = 1) {
		IsVisible = isVisible;
		R = r;
		G = g;
		B = b;
		Opacity = opacity;
	}
	bool IsVisible;//是否可见 
	double R;//颜色 
	double G;//颜色 
	double B;//颜色 
	double Opacity;//透明度 
	bool operator==(const modelVisualParams& rhs) const
	{
		return IsVisible == rhs.IsVisible &&
			R == rhs.R && G == rhs.G && B == rhs.B &&
			Opacity == rhs.Opacity;
	}
	bool operator!=(const modelVisualParams& rhs) const
	{
		return !(*this == rhs);
	}
};
//模型 
struct DescriptionParam
{
	QString name;//当前部件名字，用于唯一识别 
	QString partInfoClass;//部件种类信息:外形、部件、发动机、储箱 
	QString partInfoStage;//部件分级信息:助推级、一子级、二子级、三子级、卫星 
	QString partInfoSource;//部件来源信息:由哪个模块创建 
	QString partInfoType;//部件类型信息:翼、整流罩、壳体、储箱、边条翼等部件类型 
	QString partInfoStruct;//部件结构信息:结构舱段 
	QString partInfoDescription;//部件结构信息:描述信息 
};
//参数信息(CADModel)，每个模型构建时所用的某一参数
struct CADMODEL_LIB_EXPORT ParaInfo
{
	ParaInfo(QString name = "", double value = 0, QString unit = "mm") : name(name), value(value), unit(unit) {}
	QString name;
	double value;
	QString unit;
	//自定义参数需要
	QVector<double> PointSet;
};
//几何信息(CADModel)
struct CADMODEL_LIB_EXPORT GeomProperty
{
	GeomProperty() { type = 2; V = 0; Area = 0; }
	int type;
	double V;
	double Area;
};
//组件冲突信息(CADModel)
struct CADMODEL_LIB_EXPORT ConflictsInfo
{
	ConflictsInfo() { value = 0; }
	QString partfirst;
	QString partsecond;
	double value;
};
//质量信息（CADModel）
struct CADMODEL_LIB_EXPORT MassProperty
{
	MassProperty() {
		Density = 1; V = 0; Area = 0; Mass = 0; Xc = Yc = Zc = 0; Ixx = Iyy = Izz = Ixy = Iyz = Izx = 0; M1 = M2 = M3 = 0; M1ox = M1oy = M1oz = 0;  M2ox = M2oy = M2oz = 0;
		ix = 1; iy = 0; iz = 0; jx = 0; jy = 1; jz = 0;	type = 2; State = 0;
	}
	int State;                          //  当前质量测量状态, 0读取所有信息(标识为不可修改状态)，1只读取质量信息(可修改)
	int type;                           //  类型
	QString Name;                       //  名字
	double Density;                     //  密度
	double V;                           //  总体积
	double Area;                        //  总面积
	double EqThick;						//等效厚度
	double Mass;						//	总质量
	double Xc, Yc, Zc;					//	质心X向坐标
	double Ixx, Iyy, Izz, Ixy, Iyz, Izx;//	惯性积
	double M1, M2, M3;					//	主惯性矩
	double M1ox, M1oy, M1oz;			//  主惯性轴
	double M2ox, M2oy, M2oz;			//  主惯性轴
	double ix, iy, iz;					//	局部坐标系X轴在全局坐标系中的坐标值
	double jx, jy, jz;					//	局部坐标系y轴在全局坐标系中的坐标值
};
/*==================================================================*/
struct modelPartDefinition//每个模型有其自己的Part参数 
{
	QString name;
	int type;
	QString partPath;
	std::shared_ptr<class IPartBuilder> builder;
	QMap<QString, TopoDS_Shape> shape; // 定义几何 
	TDF_Label shapeLabel;
};
//装配体管理层，定义装配实例结构体 
struct modelPartInstance
{
	modelPartInstance()
	{
		//position = modelPositionParams();
		//visual = modelVisualParams(true, 220.0/255, 223.0/255, 227.0/255, (255.0 - 200.0)/255);
		//visual = modelVisualParams(true, 1, 1, 1, 1);
		//geomProp = GeomProperty();
		//massProp = MassProperty();
		//infoProp = DescriptionParam();
	}
	// 实例身份 
	QString instanceId;
	//装配身份
	QStringList assemblyName;
	// 装配定义
	std::shared_ptr<modelPartDefinition> def;
	// 装配属性 
	modelPositionParams position;
	modelVisualParams visual;
	// 分析数据（实例级） 
	GeomProperty geomProp;
	QMap<QString, MassProperty> massProp;
	DescriptionParam infoProp;
	std::vector<ConflictsInfo> conflicts;
	// 参数表（实例级扩展参数） 
	QMap<QString,ParaInfo> paramInfos;
	TDF_Label instanceLabel; // XCAF 实例
	double equivalentThickness = -1.0;//等效厚度
};