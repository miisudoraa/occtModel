#pragma once
/**
 * @file    CADModel.h
 * @brief   本文件为OCCT+VTK参数化建模与可视化对外接口
 * @author  xx
 * @date    2026-01-19
 * @version 1.0
 */
#include "cadmodel_global.h"
#include <QObject>
#include <QDebug>
#include <QMap>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QColor>
#include <QString>

//模型构建
#include "modelFunc.h"

#define OCC_VERSION_MAJOR 7

class CADMODEL_LIB_EXPORT CADModel : public QObject
{
	Q_OBJECT

public:
	CADModel();
	~CADModel();
	int Init(bool isreset = false);
	void printAssemblyStruct();
	// --------------------------------------基本-----------------------------------------------
	int GetCATIAVersion();           // 获取CATIA版本
	QString GetCATIAName() { return "Opencascade 7.7.0"; }		  // 获取CATIA名字
	QString GetAppPath() { return "Opencascade 7.7.0"; }            // 获取CATIA路径

	// --------------------------------------质量特性-----------------------------------------------
	QString MassProperty2QString(MassProperty mp) const; //质量特性转字符串
	MassProperty MassPropertyFromQString(QString str);  // 字符串转质量信息

	// --------------------------------------product 接口-----------------------------------------------
	QString OpenProduct(QString strCATProduct);// 打开产品文档
	QString NewProduct(QString strProductName);// 新建新产品
	QString GetCurProductName();// 获取当前对象名字，用于唯一识别，自动存储到本类
	QString GetCurProductFullName();// 获取当前对象位置
	QString GetCurProductPath();// 获取当前对象文件夹

	// --------------------------------------关闭对象-----------------------------------------------
	int CloseProductDocument();// 关闭方案
	// --------------------------------------保存-----------------------------------------------
	int SaveProductAs(QString strProductFile);// 方案另存为（生成文件夹与所有part和整体的step+xml）
	int SaveProduct();// 保存方案（如果路径为空则保存到默认路径）
	int Save2STP(QString strSTP);// 保存为STP 待定
	// -------------------------------------- part 接口-----------------------------------------------
	int ChangePartName(QString strPartName, QString newname);    // 修改part名字
	int SavePartFile(QString strPartName);					    // 保存Part文件
	int UpdatePart(QString strPartName);	        // 更新part形状
	int AddPart(QString strPartfile, QString strPartName);// 从文件添加part
	int AddPart(PartType type, QString strPartName);// 根据类型添加
	int RemovePart(QString strPartName, bool withfile = false);    // 删除part
	QString GetPartFullName(QString strPartName); // 获取part全路径
	int RemoveGeometryClass(QString partclass);	// 删除所有符合部件种类信息的part
	int RemoveGeometrySource(QString partsource);// 删除所有符合部件来源信息的part

	// -------------------------------------- 获取树结构-----------------------------------------------
	QStringList ProductList();// 获取所有part名
	QStringList BodyList(QString strPartName); // 获取part中的构造内容名
	QVector<modelPartInstance> GetInstanceSets(); //获取实例容器
	// -------------------------------------- 参数接口-----------------------------------------------
	QVector<ParaInfo> PartParameters(const QString strName);// 获取part所有参数
	int SetParameter(QString strPartName, QString strParaName, double strValue);   // 设置参数
	int SetParameter(QString strPartName, QString strParaName, QVector<double> strValues);


	// -------------------------------------- 修改位置-----------------------------------------------
	std::vector<double> GetPartPosition(QString strPartName);                // 获取part位置
	std::vector<double> GetPartRotation(QString strPartName);                // 获取part旋转
	int MovePart(QString instanceId, double x, double y, double z);         // 移动part
	int RotatePart(QString instanceId, double x, double y, double z);       // 旋转part

	// --------------------------------------质量特性-----------------------------------------------
	GeomProperty GetGeomProperty(QString strPartName, QString strBodyName);// 获取几何测量信息
	MassProperty GetMassProperty(QString strPartName, QString strBodyName, double density);  // 获取质量
	MassProperty AssembleMassProperty(std::vector<MassProperty> MP);// 装配质量特性

	// -------------------------------------- 修改颜色-----------------------------------------------
	int SetPartColor(QString strPartName, QColor color);                   // 设置part颜色
	QColor GetPartColor(QString strPartName);                              // 获取part颜色
	void SetGeomSetColorByClass(QString name, QColor color);               // 通过class设置几何集合颜色 
	void SetGeomSetTransparencyByClass(QString name, int transparency);    // 通过Class设置几何集合透明度

	// -------------------------------------- 获取信息-----------------------------------------------
	int GetPartInfoMassProperty(QString strPartName, QString bodyname, MassProperty& mp);	  // 获取部件自定义质量特性信息
	int SetPartInfoMassProperty(QString strPartName, QString bodyname, MassProperty mp);     // 设置部件自定义质量特性信息
	QString GetPartInfoClass(QString strPartName);                         // 获取部件种类信息:外形、部件、发动机、储箱
	int SetPartInfoClass(QString strPartName, QString strValue);		   // 设置部件种类信息:外形、部件、发动机、储箱
	QString GetPartInfoStage(QString strPartName);					   // 获取部件分级信息:助推级、一子级、二子级、三子级、卫星
	int SetPartInfoStage(QString strPartName, QString strValue);		   // 设置部件分级信息:助推级、一子级、二子级、三子级、卫星
	QString GetPartInfoSource(QString strPartName);						   // 获取部件来源信息:由哪个模块创建
	int SetPartInfoSource(QString strPartName, QString strValue);        // 设置部件来源信息:由哪个模块创建
	QString GetPartInfoType(QString strPartName);				   // 获取部件类型信息:翼、整流罩、壳体、储箱、边条翼等部件类型
	int SetPartInfoType(QString strPartName, QString strValue);          // 设置部件类型信息:翼、整流罩、壳体、储箱、边条翼等
	QString GetPartInfoStruct(QString strPartName);					   // 获取部件结构信息:结构舱段
	QStringList GetPartInfoStructSet();                               // 获取部件结构信息:结构舱段集合
	int SetPartInfoStruct(QString strPartName, QString strValue);        // 设置部件结构信息:结构舱段
	//获取部件等效厚度
	double GetPartEqThickness(QString strPartName);
	//设置部件等效厚度
	int SetPartEqThickness(QString strPartName, double strValue);

	QString GetPartDescriptionRef(QString strPartName) { return ""; }				                    // 获取参考对象描述信息 待定
	int SetPartDescriptionRef(QString strPartName, QString description) { return 0; }                   // 设置参考描述信息 待定

	// -------------------------------------- 干涉检查-----------------------------------------------
	std::vector<ConflictsInfo> EvaluateConflicts();// 计算干涉

	// -------------------------------------- 图像-----------------------------------------------
	int ReframeViewer();// 更新显示
	// -------------------------------------- 网格-----------------------------------------------
	int MeshExport(const QString& meshPath, double segAccuracy);                              // 导出分析网格
	int MeshExport(const QString& stpFile, const QString& meshPath, double segAccuracy);      // stp导出分析网格
	int MeshExport(const QString& meshPath, const QVector<QPair<QString, double>>& meshAccuracy, bool isSolid);
	// -------------------------------------- 不启用的功能-----------------------------------------------
	
//test
public:

public:
	int SetCATIAName(QString name) { return 0; }  // 修改CATIA名字
	int GetProductMassProperty(std::vector<std::vector<MassProperty>>& mps) { return 0; }    // 获取所有的质量特性（弃用）
	
	int LaunchCATIA() { return 0; }         // 启动CATIA
	int GetCurCATIA() { return 0; }         // 绑定当前CATIA
	int CloseCATIA() { return 0; }          // 关闭CATIA
	int ShowCATIA() { return 0; }           // 显示CATIA
	int HideCATIA() { return 0; }           // 隐藏CATIA
	bool GetCATIAVisible() { return 0; }    // 获取CATIA是否可见
	int ExecuteBackgroundProcessus(QString strExeWithArg) { return 0; }       // 通过CATIA后台执行外部程序
	int ExecuteProcessus(QString strExeWithArg) { return 0; }				 // 通过CATIA执行外部程序
	int StartCommand(QString strCommand) { return 0; }						 // 执行CATIA内部接口   "export mesh"
	int SetActiveDocument(QString docname) { return 0; }// 设置激活CATIA文档（弃用）
	int CloseDocument(QString docname) { return 0; }  // 关闭文档（弃用）
	int CloseAllDocument() { return 0; }// 关闭所有文档（弃用）
	int SaveAllDocument() { return 0; }// 由于操作catia脚本会出现某些特殊操作不会激活CATIA的未保存状态，这里采用强行所有文档另存为的方式确保最新修改状态被正确保存（弃用）
	int Save2HSF(QString strHSF) { return 0; }// 保存为HSF 待定
	int SetPartName(QString strPartName, QString newName) { return 0; }          // 修改part名字 重复
	QVector<ParaInfo> GetParameterFromFile(QString strPartFile) { return {}; }			   // 从文件获取参数，自动关闭 待定
	int SetParameterToFile(QString strPartFile, QVector<ParaInfo> paras) { return 0; }      // 设置参数到文件，自动关闭 待定
	QString GetUserProperty(QString strPartName, QString strProperty) { return ""; }                      // 获取用户自定义属性 待定
	int SetUserProperty(QString strPartName, QString strProperty, QString strValue) { return 0; }        // 设置用户自定义属性 待定
	QString GetPartDescriptionInst(QString strPartName) { return ""; }					                // 辅助质量等信息，参考MassProperty结构体定义 待定
	int SetPartDescriptionInst(QString strPartName, QString description) { return 0; }	                // 设置实际对象描述信息  待定
	QString GetPartNomenclature(QString strPartName) { return ""; }					                    // 获取Nomenclature信息 待定
	int SetPartNomenclature(QString strPartName, QString description) { return 0; }                      // 设置Nomenclature信息 待定
	QString GetPartDefinition(QString strPartName); 						                // 获取定义信息
	int SetPartDefinition(QString strPartName, QString description);	                    // 设置定义信息
	QString GetPartDescriptionRefFromFile(QString strPartName) { return ""; }				                // 获取part文件的信息 待定
	int ExecuteScript(QString strScriptfFile, QString strFunctionName) { return 0; }
	int CaptureViewerToFile(QString strCaptureFile) { return 0; }                       // 捕获当前界面到文件 待定
	int ClearPublicationList(QString strPartName) { return 0; }                           // 清空发布对象 待定
	int RemovePublication(QString strPartName, QString strPubName) { return 0; }          // 清空发布对象 待定
	QStringList PublicationList(QString strPartName) { return {}; }                        // 发布对象的发布名字 待定
	QStringList PublicationObjectList(QString strPartName) { return {}; }                  // 发布对象的对象名字 待定
	int AddPart2Publication(QString strPartName, QString pubobjname, QString pubnewname) { return 0; }  // 发布指定对象,pubobjname支持通过"."分级选择
	QString GenerateAnalysisByPublication(QStringList PartNames, std::vector<double> MeshSizes, QString analysisfilename = "") { return 0; } // 根据发布创建网格

	int AutoSetCATIAConfig() { return 0; }  // 自动配置catia参数（需要重启）：取消多编辑器警告
private:
	void Eig_JacobiJ(int n, double* Matrix, double* Eig, double* EigV, double eps);  // 质量装配
private:
	bool cur_isDirty = false;
};

