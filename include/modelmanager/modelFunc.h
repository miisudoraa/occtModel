#pragma once
/**
 * @file    ModelFunc.h
 * @brief   本文件为OCCT层的顶层封装
 * @author  xx
 * @date    2026-03-16
 * @version 
 * @updata
 * @Des
 * - 1.装配体结构的构建
 * - 2.模型的导入导出
 * - 3.模型参数的getter&setter
 * TDocStd_Document  (MDTV-XCAF)
└── Main  (/0:1)
	├── ShapeTool
	│   └── Root Assembly  (/0:1:1)
	│       ├── Part Instance  /0:1:1:1
	│       │   ├── Name        : "body0_0"
	│       │   ├── Shape       : BaseBody0 构建得到的 TopoDS_Shape
	│       │   ├── Location    : TopLoc_Location (当前为 Identity)
	│       │   ├── Color       : instance.visual (White)
	│       │   └── Reference   : Part Definition (shapeLabel)
	│       │
	│       ├── Part Instance  /0:1:1:2
	│       │   ├── Name        : "body2_0"
	│       │   ├── Shape       : BaseBody2 构建得到的 TopoDS_Shape
	│       │   ├── Location    : TopLoc_Location
	│       │   ├── Color       : instance.visual (White)
	│       │   └── Reference   : Part Definition
	│       │
	│       └── ... (更多 Part Instance)
	│
	├── Part Definitions（仅存在于 XCAF 文档中）
	│   ├── /PartDef_body0
	│   │   ├── Name    : "body0"
	│   │   └── Shape   : BaseBody0::Build()
	│   │
	│   ├── /PartDef_body2
	│   │   ├── Name    : "body2"
	│   │   └── Shape   : BaseBody2::Build()
	│   │
	│   └── ... (18 种基模定义)
	│
	└── ColorTool
		├── /0:1:1:1 → Color (White)
		├── /0:1:1:2 → Color (White)
		└── ...
 */
#include "ModelManager.h"
#include <QMap>
#include <QVector>
#include <QDomDocument>
#include <QFile>
#include <QPair>

#include <QObject>
#include <mutex>

#include <TDocStd_Document.hxx>
#include <TDF_Label.hxx>
#include <STEPCAFControl_Writer.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <TDF_Tool.hxx>
#include <TDataStd_AsciiString.hxx>

#include "PartBuilderManager.h"
//网格
#include <StlAPI_Writer.hxx>
#include <BRepMesh_IncrementalMesh.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <IMeshTools_Parameters.hxx>

struct MeshPoint
{
	size_t id;
	double x;
	double y;
	double z;
};
struct MeshFace
{
	size_t id;
	size_t n1;
	size_t n2;
	size_t n3;
};
struct MeshPart
{
	size_t id;
	std::vector<MeshPoint> nodes;
	std::vector<MeshFace> faces;
	std::string partName;
	int partType;
};

class ModelFunc
{
public:
	static ModelFunc& Instance()
	{
		static ModelFunc instance;
		return instance;
	}
	//设置产品名
	void setProductName(const QString productName);
	//设置产品地址
	void setProductPath(const QString productPath);
	//获取产品名
	QString getProductName();
	//获取产品地址
	QString getProductPath();
	//创建总装
	TDF_Label createHeadAssembly(const QString& name, ModelManager* modelManager);
	//创建part
	std::shared_ptr<modelPartDefinition> createPart(const QString partPath, const QString name, const PartType type);
	//创建实例
	TDF_Label createInstance(const QString& partName, const QString& instName);
	//获取实例
	QVector<modelPartInstance>& getinstanceSets();
	//获取part容器
	QVector<std::shared_ptr<modelPartDefinition>>& getCreatedParts();
	//修改part名称
	bool renamePart(QString oldName, QString newname);
	//获取实例构建参数
	QVector<ParaInfo> getBuildParams(const QString& instanceId);
	//设置实例构建参数
	int setBuildParams(QString instanceId, QString strParaName, double strValue);
	//设置点集构建参数
	int setBuildParams(QString instanceId, QString strParaName, QVector<double> strValues);
	//设置位置参数
	modelPartInstance setPositionParams(const QString& instanceId, double x, double y, double z);
	//设置旋转参数
	modelPartInstance setRotateParams(const QString& instanceId, double Alpha, double Beta, double Gamma);
	// 获取位置参数
	modelPositionParams getPositionParams(const QString& instanceId);
	//设置可视化参数
	modelPartInstance setVisualParams(const QString& instanceId, bool IsVisible, double R, double G, double B, double Opacity);
	//获取可视化参数
	modelVisualParams getVisualParams(const QString& instanceId);

	//获取几何信息
	GeomProperty GetGeomProperty(QString instanceId, QString strBodyName);
	//获取质量信息
	MassProperty GetMassProperty(QString strPartName, QString strBodyName, double density);
	//设置描述信息
	int setDescriptionParam(const QString& instanceId, const DescriptionParam desParams);
	//获取描述信息
	DescriptionParam getDescriptionParam(const QString& instanceId);
	double getEquivalentThickness(const QString& instanceId);
	int setEquivalentThickness(const QString& instanceId,double value);
	//移除实例
	bool removeInstance(const QString& instanceId);
	//导出模型
	bool exportModel(const QString& xmlPath);
	//导出step
	bool exportStep(const QString& stepPath);
	//导入模型
	bool importModel(const QString& projectPath);
	//导出实例
	bool exportInstance(const QString& Path);
	//更新形状
	bool updateShape(const QString InstanceId);
	//清除所有容器
	void ClearAllSet();
	//计算实例质量参数
	MassProperty calcularMassParam(const QString instanceId, double density);
	//计算整体质量参数
	MassProperty calcularAssemblyMassParam(std::vector<MassProperty> mps);
	//设置指定实例质量参数
	int SetPartMassProperty(QString strPartName, QString bodyname, MassProperty mp);
	//删除所有符合部件种类的part
	int RemoveByClass(const QString& partclass);
	//删除所有符合部件来源的part
	int RemoveBySource(const QString& partsource);
	//TopoDS_Shape直接生成网格
	int generateMesh(const QString& meshPath, double segAccuracy);
	//从stp文件生成网格
	int generateMesh(const QString& stpFile, const QString& meshPath, double segAccuracy);
	//TopoDS_Shape直接生成不同部件精度的网格
	int generateMesh(const QString& meshPath, const QVector<QPair<QString, double>>& meshAccuracy, bool isSolid);

private:

	//递归遍历xcaf获取实例shape
	void transferRecursive(const TDF_Label& label, Handle(XCAFDoc_ShapeTool) tool,
		STEPCAFControl_Writer& writer, std::vector<TDF_Label>& transferred);
	bool exportXml(const QString& xmlPath);
	//label转地址
	QString labelToPath(const TDF_Label& label);
	//part节点定义
	void writePartDefinitions(QDomDocument& doc, QDomElement& projectElem, const QString& xmlPath);
	//实例节点定义
	void writeInstances(QDomDocument& doc, QDomElement& projectElem);
	// ----写点集字段----
	void writePoints(QDomElement& paramElem, const QVector<double>& pointSet);
	// ----写位置字段----
	void writePosition(QDomDocument& doc, QDomElement& instElem, const modelPositionParams& pos);
	// ----写可视化参数字段----
	void writeVisual(QDomDocument& doc, QDomElement& instElem, const modelVisualParams& vis);
	//从xml中获取string
	QString getTextFromXml(const QDomElement& parent, const QString& tag, const QString& def = "");
	//从xml中获取Double
	double getDoubleFromXml(const QDomElement& parent, const QString& tag, double def = 0);
	//从xml中获取Int
	int getIntFromXml(const QDomElement& parent, const QString& tag, int def = 0);
	//构造装配结构
	int buildAssemblyStructure(const QString& assemblyName, ModelManager* modelManager);
	//生成msh文件
	int writeMeshFile(const QString& mshPath, std::vector<MeshPart> Parts);
	//生成网格时设置气动网格交叠
	void setOverLapForAero(double value, bool isSolid);
private:
	ModelFunc();
	~ModelFunc();
	ModelFunc(const ModelFunc&) = delete;
	ModelFunc& operator=(const ModelFunc&) = delete;
private:
	QString cur_productPath;
	QString cur_productName;
	//ModelManager* modelManager;
	//TDF_Label rootInstance;                     // 根实例
	QMap<QString, TDF_Label> assemblyDefs;      // 装配定义
	QVector<std::shared_ptr<modelPartDefinition>> partDefs;
	QVector<modelPartInstance> instanceSets;

	mutable std::mutex m_mutex;
//test
public:
};
