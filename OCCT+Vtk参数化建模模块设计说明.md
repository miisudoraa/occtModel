# OCCT+Vtk参数化建模模块设计说明

## 模块说明

​		通过OCCT+VTK实现参数化建模与模型装配显示。

## 模块功能

```c++
/*==================方法预设========================*/
/*VTK接口
* 将模型加入渲染器：bool addToRenderer(vtkRenderer* renderer)
*/

/*模型构建参数
* 获取指定模型构造参数：modelPartParams getPartParams(Qstring name);
* 设置指定模型构造参数：bool setPartParams(Qstring name, const modelPartParams& params);
* 获取指定模型位姿参数：modelPositionParams getPositionParams(QString name);
* 设置指定模型位姿参数：bool setPositionParams(QString name,modelPositionParams& params);
* 获取指定模型可视化参数：modelVisualParams getVisualParams(QString name);
* 设置指定模型可视化参数：bool setVisualParams(QString name, const modelVisualParams& params);
* 获取指定模型信息：modelOtherParam getModelInfo(QString name);
* 设置指定模型信息：bool setModelInfo(QString name,modelOtherParam& Info);
* 获取参数信息（CADModel）：ParaInfo getParaInfo(Qstring name);
* 设置参数信息（CADModel）：bool setParaInfo(QString name,ParaInfo& info);
* 获取模型几何信息（CADModel）：GeomProperty getGeomProperty(QString name);
* 设置模型几何信息（CADModel）：bool setGeomProperty(QString name, GeomProperty& geom);
* 获取组件冲突信息（CADModel）：std::vector<ConflictsInfo> getConflictsInfo(QString name);
* 获取质量信息（CADModel）：MassProperty getMassProperty(QString name);
* 设置质量信息（CADModel）：bool setMassProperty(QString name, MassProperty& mass);
*/

/*模型装配
* 初始化模型管理器：bool initModelManager();
* 创建空总装：TDF_Label createRootAssembly(const QString& name);
* 创建空子装：TDF_Label createSubAssembly(const TDF_Label& parent, const QString& name);
* 创建实例：TDF_Label addInstance(const TDF_Label& assembly, modelPartInstance& instance);
* 打印装配结构：void printAssemblyStructure();
* 获取装配树结构：QVector<QString> getAssemblyTreeStructure();
* 删除指定实例：bool removeInstance(Qstring name);
* 删除所有符合类型实例：bool removeInstancesByType(QString type);
* 删除指定子装(part)：bool removeSubAssembly(Qstring name);
* 删除总装：bool removeRootAssembly();
* 修改总装名称：bool renameRootAssembly(const QString& oldName, const QString& newName);
* 修改子装(part)名称：bool renameSubAssembly(const QString& oldName, const QString& newName);
* 修改实例名称：bool renameInstance(const QString& oldName, const QString& newName);
*/

/*VTK操作（待定）
* 界面背景色修改：bool setBackGroundColor(vtkRenderer* renderer, double r, double g, double b);
* 相机位置平移： bool panCamera(vtkRenderer* renderer, double deltaX, double deltaY);
* 相机旋转： bool rotateCamera(vtkRenderer* renderer, double angleX, double angleY);
* 选中指定模型：VtkActor* selectModelActor(vtkRenderer* renderer);
* 修改选中模型位置：bool moveSelectedModelActor(VtkActor* selectActor, double deltaX, double deltaY, double deltaZ);
* 修改选中模型旋转：bool rotateSelectedModelActor(VtkActor* selectActor, double angleX, double angleY, double angleZ);
* 修改选中模型缩放：bool scaleSelectedModelActor(VtkActor* selectActor, double scaleFactor);
* 修改选中模型可视化参数：bool setSelectedModelVisualParams(VtkActor* selectActor, const modelVisualParams& params);
* 模型计算干涉：QVector<ConflictsInfo> EvaluateConflicts();
*/

/*获取/设置选中actor详细信息
* 获取子装(part)名：QString getSubAssemblyName(const QString name);
* 修改子装(part)名：bool setSubAssemblyName(const QString oldName, const QString& newName);
* 获取子装(part)种类信息：QString getSubAssemblyType(const QString name);
* 修改子装(part)种类信息：bool setSubAssemblyType(const QString name, const QString& type);
* 获取子装(part)分级信息：QString getSubAssemblyLevel(constQString name);
* 修改子装(part)分级信息：bool setSubAssemblyLevel(const QString name, const QString& level);
* 获取子装(part)来源信息：QString getSubAssemblySource(const QString name);
* 修改子装(part)来源信息: bool setSubAssemblySource(const QString name, const QString& source);
* 获取子装(part)类型信息：QString getSubAssemblyCategory(const QString name);
* 修改子装(part)类型信息：bool setSubAssemblyCategory(const QString name, const QString& category);
* 获取子装(part)结构信息：QString getSubAssemblyStructure(const QString name);
* 修改子装(part)结构信息：bool setSubAssemblyStructure(const QString name, const QString& structure);
* 获取子装(part)描述信息：QString getSubAssemblyDescription(const QString name);
* 修改子装(part)描述信息：bool setSubAssemblyDescription(const QString name, const QString& description);
*/

/*模型导出
* Vtk导出整体模型网格：bool exportModelToVtk(const QString& filePath,const QString& fileName,const QString fileType);
* OCCT导出Step模型：bool exportModelToStep(const QString& filePath, const QString& fileName);
*/
/*外部模型导入
* 
*/
```



## 参数设计

### 模型构建参数

```c++
//模型构造参数
struct modelParams
{
	double Length;//舱体长度
	double Radius0;//舱头半径
	double Radius1;//舱尾半径
	std::string Type() const override
	{
		return "";
	}
};
```

### 整体参数构建

```c++
//模型位姿参数 
struct modelPositionParams
{
	double Xo;//参考点x 
	double Yo;//参考点y 
	double Zo;//参考点z 
	double Alpha;//绕X轴旋转角度 
	double Beta;//绕Y轴旋转角度 
	double Gamma;//绕Z轴旋转角度 
	bool operator==(const modelPositionParams& rhs) const
};
//模型可视化参数
struct modelVisualParams
{
	bool IsVisible;//是否可见 
	double R;//颜色 
	double G;//颜色 
	double B;//颜色 
	double Opacity;//透明度 
};
//模型 
struct modelOtherParam
{
	QString name;//当前部件名字，用于唯一识别 
	QString partInfoClass;//部件种类信息:外形、部件、发动机、储箱 
	QString partInfoStage;//部件分级信息:助推级、一子级、二子级、三子级、卫星 
	QString partInfoSource;//部件来源信息:由哪个模块创建 
	QString partInfoType;//部件类型信息:翼、整流罩、壳体、储箱、边条翼等部件类型 
	QString partInfoStruct;//部件结构信息:结构舱段 
	QString partInfoDescription;//部件结构信息:描述信息 
};
//参数信息(CADModel)
struct ParaInfo
{
	ParaInfo() { value = 0; }
	QString name;
	double value;
	QString unit;
};
//几何信息(CADModel)
struct GeomProperty
{
	GeomProperty() { type = 2; V = 0; Area = 0; }
	int type;
	double V;
	double Area;
};
//组件冲突信息(CADModel)
struct ConflictsInfo
{
	ConflictsInfo() { value = 0; }
	QString partfirst;
	QString partsecond;
	double value;
};
//质量信息（CADModel）
struct MassProperty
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
struct modelPartDefinition//每个模型有其自己的Part参数结构体，他们之间包括结构体命名也并不相同 
{
	QString name;
	QString type;
	std::shared_ptr<class IPartBuilder> builder;
	TopoDS_Shape shape; // 定义几何 
	TDF_Label shapeLabel;
};
//装配体管理层，定义装配实例结构体 
struct modelPartInstance
{
	// 装配身份 
	QString instanceId;
	// 装配定义
	std::shared_ptr<modelPartDefinition> def;
	// 装配属性 
	modelPositionParams position;
	modelVisualParams visual;
	// 分析数据（实例级） 
	GeomProperty geomProp;
	MassProperty massProp;
	modelOtherParam infoProp;
	std::vector<ConflictsInfo> conflicts;
	// 参数表（实例级扩展参数） 
	std::vector<ParaInfo> paramInfos;
};
//显示实例结构
struct modelVisualInstance
{
	QString instanceId;//装配身份
	TDF_Label instLabel;//实例label
	vtkSmartPointer<vtkActor> actor;//可视化对象
	vtkSmartPointer<vtkMapper> mapper;//缓存
	modelPositionParams position; // 同步位置缓存
	modelVisualParams   visual;   // 同步可视化参数缓存

	bool dirtyTransform = false;//藏位变换标记
	bool dirtyVisual = false;//藏可视化变换标记
};
```





## 架构设计

```
模型构建层|负责模型构建
模型管理层|负责装配管理模型
类型转换层|负责将Shape模型转换成VtkActor
可视化实例管理层|负责管理可视化实例
显示控制层|内存有模型显示相关功能
view层|负责显示装配
GUI层|将显示窗口嵌入QtWidget
```

## 层级功能

### 模型构建层

#### 功能

​		负责基础模型构建，通过一系列虚函数管理18个基础模型。

#### 对外接口

```c++
/**
* @brief 执行几何构建
* @param
* @return true构建成功/false构建失败
*/
virtual bool Build() = 0;
/**
* @brief 返回构建类型
* @param
* @return 
* - "BaseBody1"
* - "BaseWing1"
*/
virtual std::string BuilderType() const = 0;
/**
* @brief 返回构建的几何形状
* @param
* @return Shape
*/
virtual const TopoDS_Shape& Shape() const = 0;
/**
* @brief 返回构建参数
* @param
* @return
* - Body1Params
* - Wing1Params
* - Head2Params
*/
virtual const BuilderParams& Params() const = 0;
```

#### 主要构建函数

```c++
//其中一个模型的构建函数
bool BaseBody1::Build()
{
	//构造母线
	TopoDS_Wire generatrix = this->BuildSectionLine(m_params.Length, m_params.Radius0, m_params.Radius1);
	gp_Ax1 axis(gp_Pnt(0.0, 0.0, 0.0), gp_Dir(1.0, 0.0, 0.0));
	//绕x轴旋转成实体
	BRepPrimAPI_MakeRevol revol(generatrix,axis,2.0*M_PI, Standard_True);
	if (!revol.IsDone())
		return false;

	m_shape = revol.Shape();
	return true;
}
```

### 模型管理层

#### 功能

​		将所需part组装成装配体进行管理。

#### 管理结构

```
RootNode(rootassembly)
ㄴmodelPartDefinition (Def1)
  ㄴbuilder->Shape()
ㄴmodelPartDefinition (Def2)
  ㄴbuilder->Shape()
ㄴsubNode1(subassembly)
  ㄴinstance1
    ㄴdef → Def1
    ㄴposition
    ㄴvisual
  ㄴinstance2
  ㄴinstance3
ㄴsubNode2(subassembly)
  ㄴinstance1
ㄴsubNode3(subassembly)
  ㄴsubNode3-1(subassembly)
    ㄴinstance1
    ㄴinstance2
  ㄴsubNode3-2(subassembly)
    ㄴinstance1
```

​		该结构为类Catia装配体的结构，整个RootNode为一个总装模型，其中一个subNode1为一个part，part可以为一个实例模型，亦可以为一个新的总装。

#### 对外接口

```c++
//创建part定义
TDF_Label createPartDefinition(modelPartDefinition& def);

//创建装配体
TDF_Label createRootAssembly(const QString& name);
TDF_Label createSubAssembly(const TDF_Label& parent, const QString& name);

//添加装配实例
TDF_Label addInstance(const TDF_Label& assembly,modelPartInstance& instance);
//返回文档
Handle(TDocStd_Document) document() const { return m_doc; }
//返回 ShapeTool
Handle(XCAFDoc_ShapeTool) shapeTool() const { return m_shapeTool; }
```

### 类型转换层

#### 功能

​		负责将OCCT的几何模型TopoDS_Shape转换成Vtk网格类型VtkActor。

#### 对外接口

```c++
//转换结果
struct Result
{
	vtkSmartPointer<vtkActor>  actor;
	vtkSmartPointer<vtkPolyDataMapper> mapper;
};
//转换函数
Result Convert(const TopoDS_Shape& shape);
```

### 可视化管理层

#### 功能

​		用于管理转换后的vtkActor类型的显示和交互。

#### 管理结构

```c++
QMap<QString, modelVisualInstance> m_visualInstances
VisualInstanceMAP
ㄴ<Key1,modelVisualInstance1>
ㄴ<Key2,modelVisualInstance2>
ㄴ<Key3,modelVisualInstance3>

```

#### 对外接口

```c++
//添加显示实例
bool addVisualInstance(const modelPartInstance& inst, const TDF_Label& instLabel);
//返回实例映射
QMap<QString, modelVisualInstance> getVisualInstances() const;
//移除实例
bool removeVisualInstance(const QString& instanceId);
//查询
modelVisualInstance* findVisualInstance(const QString& instanceId);
//同步实例
bool syncInstance(const modelPartInstance& inst);
//刷新
void refresh();
```

