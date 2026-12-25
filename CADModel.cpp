#include "CADModel.h"
#include <QStringList>
#include "gmsh.h"
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>



//工具函数，不暴露
//根据label获取TDataStd_Name，外部已做唯一化
static QString labelName(const TDF_Label& label)
{
	Handle(TDataStd_Name) nameAttr;
	if (label.FindAttribute(TDataStd_Name::GetID(), nameAttr))
	{
		return QString::fromStdWString(nameAttr->Get().ToWideString());
	}
	return QString();
}

//================================================//
CADModel::CADModel()
{

}

CADModel::~CADModel()
{
}


int CADModel::Init(bool isreset)
{
	//加载注册得模型
	return 0;
}

int CADModel::GetCATIAVersion()
{
	return OCC_VERSION_MAJOR;
}

/**
 * @brief 质量特性转字符串
 * @param mp 质量信息结构体
 * @return s 转换后字符串
 */
QString CADModel::MassProperty2QString(MassProperty mp) const
{
	QString s;
	QTextStream ts(&s);
	ts.setRealNumberNotation(QTextStream::FixedNotation);
	ts.setRealNumberPrecision(6);
	ts << "State: " << mp.State << "\n";
	ts << "type: " << mp.type << "\n";
	ts << "Name: " << mp.Name << "\n";
	ts << "Density: " << mp.Density << "\n";
	ts << "V: " << mp.V << "\n";
	ts << "Area: " << mp.Area << "\n";
	ts << "Mass: " << mp.Mass << "\n";
	ts << "Xc: " << mp.Xc << " Yc: " << mp.Yc << " Zc: " << mp.Zc << "\n";
	ts << "Ixx: " << mp.Ixx << " Iyy: " << mp.Iyy << " Izz: " << mp.Izz << " Ixy: " << mp.Ixy << " Iyz: " << mp.Iyz << " Izx: " << mp.Izx << "\n";
	ts << "M1: " << mp.M1 << " M2: " << mp.M2 << " M3: " << mp.M3 << "\n";
	ts << "M1ox: " << mp.M1ox << " M1oy: " << mp.M1oy << " M1oz: " << mp.M1oz << "\n";
	ts << "M2ox: " << mp.M2ox << " M2oy: " << mp.M2oy << " M2oz: " << mp.M2oz << "\n";
	ts << "ix: " << mp.ix << " iy: " << mp.iy << " iz: " << mp.iz << "\n";
	ts << "jx: " << mp.jx << " jy: " << mp.jy << " jz: " << mp.jz << "\n";
	return s;
}
/**
 * @brief 字符串转质量信息
 * @param str 质量信息字符串
 * @return mp 转换后质量信息结构体值
 */
MassProperty CADModel::MassPropertyFromQString(QString str)
{
	MassProperty mp;
	QStringList lines = str.split('\n', QString::SkipEmptyParts);
	for (const QString& line : lines)
	{
		QTextStream ts(const_cast<QString*>(&line));
		QString key;
		ts >> key;

		if (key == "State:")
		{
			ts >> mp.State;
		}
		else if (key == "type:")
		{
			ts >> mp.type;
		}
		else if (key == "Name:")
		{
			mp.Name = line.mid(QString("Name:").length()).trimmed();
		}
		else if (key == "Density:")
		{
			ts >> mp.Density;
		}
		else if (key == "V:")
		{
			ts >> mp.V;
		}
		else if (key == "Area:")
		{
			ts >> mp.Area;
		}
		else if (key == "Mass:")
		{
			ts >> mp.Mass;
		}
		else if (key == "Xc:")
		{
			ts >> mp.Xc;
			ts >> key; // Yc:
			ts >> mp.Yc;
			ts >> key; // Zc:
			ts >> mp.Zc;
		}
		else if (key == "Ixx:")
		{
			ts >> mp.Ixx;
			ts >> key; ts >> mp.Iyy;
			ts >> key; ts >> mp.Izz;
			ts >> key; ts >> mp.Ixy;
			ts >> key; ts >> mp.Iyz;
			ts >> key; ts >> mp.Izx;
		}
		else if (key == "M1:")
		{
			ts >> mp.M1;
			ts >> key; ts >> mp.M2;
			ts >> key; ts >> mp.M3;
		}
		else if (key == "M1ox:")
		{
			ts >> mp.M1ox;
			ts >> key; ts >> mp.M1oy;
			ts >> key; ts >> mp.M1oz;
		}
		else if (key == "M2ox:")
		{
			ts >> mp.M2ox;
			ts >> key; ts >> mp.M2oy;
			ts >> key; ts >> mp.M2oz;
		}
		else if (key == "ix:")
		{
			ts >> mp.ix;
			ts >> key; ts >> mp.iy;
			ts >> key; ts >> mp.iz;
		}
		else if (key == "jx:")
		{
			ts >> mp.jx;
			ts >> key; ts >> mp.jy;
			ts >> key; ts >> mp.jz;
		}
	}
	return mp;
}


/**
 * @brief 打开外部模型
 * @param strCATProduct 外部模型OCCT_Project.step路径
 * @return project名
 */
QString CADModel::OpenProduct(QString strCATProduct)
{
	ModelFunc::Instance().importModel(strCATProduct);
	auto insts = ModelFunc::Instance().getinstanceSets();

	ModelFunc::Instance().setProductPath(strCATProduct);
	QFileInfo fileInfo(strCATProduct);
	QString name = fileInfo.baseName();
	ModelFunc::Instance().setProductName(name);
	return ModelFunc::Instance().getProductName();
}

/**
 * @brief 创建新产品
 * @param strProductName 产品路径/总装路径
 * @return strProductName 产品路径
 */
QString CADModel::NewProduct(QString strProductName)
{
	ModelFunc::Instance().ClearAllSet();
	ModelFunc::Instance().setProductName(strProductName);
	return strProductName;
}

/**
 * @brief 获取当前产品名
 * @param
 * @return 产品名
 */

QString CADModel::GetCurProductName()
{
	return ModelFunc::Instance().getProductName() + ".xml";
}
/**
 * @brief 获取当前对象全名
 * @param
 * @return 全名
 */
QString CADModel::GetCurProductFullName()
{
	return ModelFunc::Instance().getProductPath();
}
/**
 * @brief 获取当前对象所在文件夹
 * @param
 * @return 所在文件夹
 */
QString CADModel::GetCurProductPath()
{
	QFileInfo fileInfo(ModelFunc::Instance().getProductPath());
	QDir dir = fileInfo.dir();
	return dir.absolutePath();
}
int CADModel::CloseProductDocument()
{
	ModelFunc::Instance().ClearAllSet();
	return 0;
}
/**
 * @brief 添加Part
 * @param
 * - strPartName Part名
 * - strPartfile 文件全名
 * @return 0
 */
int CADModel::AddPart(QString strPartfile, QString strPartName)
{
	auto partPtr = ModelFunc::Instance().createPart(strPartfile, strPartName, Generate_Export);
	if (partPtr == nullptr)
	{
		qWarning() << strPartName << "部件创建失败，path：" << strPartfile;
		return -1;
	}
	TDF_Label partInst = ModelFunc::Instance().createInstance(
		strPartName,           // Part Definition 名
		strPartName           // Instance 名（首个实例）
	);
	
	auto& insts = ModelFunc::Instance().getinstanceSets();
	modelPartInstance inst;
	bool found = false;
	for (const auto& item : insts)
	{
		if (item.instanceId == strPartName)
		{
			inst = item;
			found = true;
			break;
		}
	}
	if (!found)
	{
		qWarning() << "AddPart: can't find instance:" << strPartName;
		return -1;
	}
	return 0;
}
/**
 * @brief 添加Part
 * @param
 * - strPartName Part名
 * - type 模型类型
 * @return 0
 */
int CADModel::AddPart(PartType type, QString strPartName)
{
	// 创建形状
	auto partPtr = ModelFunc::Instance().createPart("", strPartName, type);
	if (partPtr == nullptr)
	{
		qWarning() << strPartName << QString::fromLocal8Bit("部件创建失败，type：") << type;
		return 0;
	}
	TDF_Label partInst = ModelFunc::Instance().createInstance(
		strPartName,           // Part Definition 名
		strPartName           // Instance 名（首个实例）
	);
	//创建可视化实例
	auto& insts = ModelFunc::Instance().getinstanceSets();
	modelPartInstance inst;
	bool found = false;
	for (const auto& item : insts)
	{
		if (item.instanceId == strPartName)
		{
			inst = item;
			found = true;
			break;
		}
	}
	if (!found)
	{
		qWarning() << "AddPart: can't find instance:" << strPartName;
		return -1;
	}
	
	return 0;
}

/**
 * @brief 移除Part
 * @param
 * - strPartName Part形状名
 * - withfile 是否连同删除文件
 * @return 0
 */
int CADModel::RemovePart(QString strPartName, bool withfile)
{
	if (!ModelFunc::Instance().removeInstance(strPartName))
	{
		return -1;
	}
	return 0;
}
QString CADModel::GetPartFullName(QString strPartName)
{
	auto& instances = ModelFunc::Instance().getinstanceSets();
	for (const auto& inst : instances)
	{
		if (inst.instanceId == strPartName)
		{
			if (inst.def)
				return inst.def->partPath;
			break;
		}
	}
	return QString();
}
int CADModel::RemoveGeometryClass(QString partclass)
{
	return ModelFunc::Instance().RemoveByClass(partclass);
}
int CADModel::RemoveGeometrySource(QString partsource)
{
	return ModelFunc::Instance().RemoveBySource(partsource);
}
/**
 * @brief   打印装配结构
 * @param
 * @return
 */
void CADModel::printAssemblyStruct()
{
	//ModelFunc::Instance().printStruct();
}



/*
 * @brief 产品另存为
 * @param strProductName 产品路径/总装路径
 * @return 0 另存成功
 */
int CADModel::SaveProductAs(QString strProductFile)
{
	QFileInfo fileInfo(strProductFile);
	QString productName = fileInfo.baseName();
	QString productPath = fileInfo.absolutePath() + "/" + productName;
	QString xmlFile = productPath + ".xml";
	if (!ModelFunc::Instance().exportModel(xmlFile))
	{
		return -1;
	}
	ModelFunc::Instance().setProductPath(xmlFile);
	return 0;
}
/**
 * @brief 产品保存（目前只做到保存在根目录）
 * @param strProductName 产品路径/总装路径
 * @return 0 另存成功
 */
int CADModel::SaveProduct()
{
	QString dir = this->GetCurProductFullName();
	QFileInfo fileinfo(dir);
	QString parentPath = fileinfo.absolutePath();
	QString productName = fileinfo.baseName();
	return SaveProductAs(parentPath + "/" + productName);
}

/**
 * @brief 生成stp文件
 * @param strSTP 几何模型保存路径
 * @return 0 另存成功
 */
int CADModel::Save2STP(QString strSTP)
{
	if (!ModelFunc::Instance().exportStep(strSTP))
	{
		return -1;
	}
	return 0;
}




/**
 * @brief 获取Part所有参数
 * @param
 * - strName 目标part名
 * @return 参数表
 */

QStringList CADModel::ProductList()
{
	QStringList list;
	auto instanceSet = ModelFunc::Instance().getinstanceSets();
	for (auto it : instanceSet)
	{
		list.append(it.instanceId);
	}
	return  list;
}

/**
 * @brief 获取Part的构造内容列表
 * @param
 * - strPartName 目标part名
 * @return 部件构造列表
 */
QStringList CADModel::BodyList(QString strPartName)
{
	auto& insts = ModelFunc::Instance().getinstanceSets();
	for (const auto& inst : insts)
	{
		if (inst.instanceId == strPartName)
		{
			if (!inst.def)
				return QStringList();
			auto shapelist = inst.def->shape;
			QStringList bodylist;
			for (auto it = shapelist.begin(); it != shapelist.end(); it++)
			{
				bodylist.append(it.key());
			}
			return bodylist;
		}
	}
	return QStringList();
}

QVector<modelPartInstance> CADModel::GetInstanceSets()
{
	return ModelFunc::Instance().getinstanceSets();
}


/**
 * @brief 获取part所有参数
 * @param strName 目标part名
 * @return part构造参数数组
 */
QVector<ParaInfo> CADModel::PartParameters(const QString strName)
{
	return ModelFunc::Instance().getBuildParams(strName);
}

/**
 * @brief 设置part目标参数
 * @param strPartName 目标part名
 * @param strParaName 目标参数名
 * @param strValue 目标参数值
 * @return 0 设置成功
 */
int CADModel::SetParameter(QString strPartName, QString strParaName, double strValue)
{
	return ModelFunc::Instance().setBuildParams(strPartName, strParaName, strValue);
}
int CADModel::SetParameter(QString strPartName, QString strParaName, QVector<double> strValues)
{
	return ModelFunc::Instance().setBuildParams(strPartName, strParaName, strValues);
}
/**
 * @brief 获取Part位置
 * @param
 * - strPartName 目标part名
 * @return
 */
std::vector<double> CADModel::GetPartPosition(QString strPartName)
{
	std::vector<double> position(3);
	position[0] = ModelFunc::Instance().getPositionParams(strPartName).Xo / 1000;
	position[1] = ModelFunc::Instance().getPositionParams(strPartName).Yo / 1000;
	position[2] = ModelFunc::Instance().getPositionParams(strPartName).Zo / 1000;
	return position;
}
/**
 * @brief 获取Part旋转
 * @param
 * - strPartName 目标part名
 * @return
 */
std::vector<double> CADModel::GetPartRotation(QString strPartName)
{
	std::vector<double> rotate(3);
	rotate[0] = ModelFunc::Instance().getPositionParams(strPartName).Alpha / 180 * PI;
	rotate[1] = ModelFunc::Instance().getPositionParams(strPartName).Beta / 180 * PI;
	rotate[2] = ModelFunc::Instance().getPositionParams(strPartName).Gamma / 180 * PI;

	return rotate;
}
/**
 * @brief 设置位置参数
 * @param
 * - instanceId 目标实例
 * - x x坐标
 * - y y坐标
 * - z z坐标
 * @return
 */
int CADModel::MovePart(QString instanceId, double x, double y, double z)
{
	//参数转为mm
	double xmm = x * 1000;
	double ymm = y * 1000;
	double zmm = z * 1000;
	modelPartInstance inst = ModelFunc::Instance().setPositionParams(instanceId, xmm, ymm, zmm);
	return 0;
}
/**
 * @brief 设置旋转参数
 * @param
 * - instanceId 目标实例
 * - Alpha 绕x轴旋转角度
 * - Beta 绕y轴旋转角度
 * - Gamma 绕z轴旋转角度
 * @return
 */
int CADModel::RotatePart(QString instanceId, double x, double y, double z)
{
	//弧度转角度
	double xAngle = x / PI * 180;
	double yAngle = y / PI * 180;
	double zAngle = z / PI * 180;
	modelPartInstance inst = ModelFunc::Instance().setRotateParams(instanceId, xAngle, yAngle, zAngle);
	return 0;
}


/**
 * @brief 获取几何参数
 * @param
 * - strPartName 实例名
 * - strBodyName 弹体名
 * @return
 */
GeomProperty CADModel::GetGeomProperty(QString strPartName, QString strBodyName)
{

	return ModelFunc::Instance().GetGeomProperty(strPartName, strBodyName);
}

/**
 * @brief 获取质量信息
 * @param
 * - strPartName 实例名
 * - strBodyName 弹体名
 * - density 密度
 * @return
 */
MassProperty CADModel::GetMassProperty(QString strPartName, QString strBodyName, double density)
{
	MassProperty mp = ModelFunc::Instance().calcularMassParam(strPartName, density);
	return mp;
}
/**
 * @brief 设置颜色
 * @param
 * - strPartName 实例名
 * - color 颜色参数
 * @return
 */
int CADModel::SetPartColor(QString strPartName, QColor color)
{
	double r = color.redF();
	double g = color.greenF();
	double b = color.blueF();
	double a = 1 - color.alphaF();
	modelPartInstance inst = ModelFunc::Instance().setVisualParams(strPartName, true, r, g, b, a);
	return 0;
}
/**
 * @brief 获取颜色
 * @param
 * - strPartName 实例名
 * @return
 */
QColor CADModel::GetPartColor(QString strPartName)
{
	modelVisualParams visualParams = ModelFunc::Instance().getVisualParams(strPartName);
	QColor color;
	color.setRgbF(visualParams.R, visualParams.G, visualParams.B, 1 - visualParams.Opacity);
	return color;
}
/**
 * @brief 根据class设置颜色
 * @param
 * - strPartName 实例名
 * @return
 */
void CADModel::SetGeomSetColorByClass(QString name, QColor color)
{
}
/**
 * @brief 根据class设置alpha
 * @param
 * - strPartName 实例名
 * @return
 */
void CADModel::SetGeomSetTransparencyByClass(QString name, int transparency)
{
	for (const auto& inst : ModelFunc::Instance().getinstanceSets())
	{
		if (inst.infoProp.partInfoClass == name)
		{
			QColor color(inst.visual.R * 255, inst.visual.G * 255, inst.visual.B * 255, transparency);
			SetPartColor(inst.instanceId, color);
		}
	}
}
// 获取部件自定义质量特性信息
int CADModel::GetPartInfoMassProperty(QString strPartName, QString bodyname, MassProperty& mp)
{
	mp = ModelFunc::Instance().GetMassProperty(strPartName, bodyname, 1);
	if (mp.type == -1)
	{
		return -1;
	}
	return 0;
}
//设置部件自定义质量信息
int CADModel::SetPartInfoMassProperty(QString strPartName, QString bodyname, MassProperty mp)
{
	return ModelFunc::Instance().SetPartMassProperty(strPartName, bodyname, mp);
}
// 获取部件种类信息:外形、部件、发动机、储箱
QString CADModel::GetPartInfoClass(QString strPartName)
{
	return ModelFunc::Instance().getDescriptionParam(strPartName).partInfoClass;
}
//设置部件种类信息
int CADModel::SetPartInfoClass(QString strPartName, QString strValue)
{
	auto desParams = ModelFunc::Instance().getDescriptionParam(strPartName);
	desParams.partInfoClass = strValue;
	return ModelFunc::Instance().setDescriptionParam(strPartName, desParams);
}
// 获取部件分级信息:助推级、一子级、二子级、三子级、卫星
QString CADModel::GetPartInfoStage(QString strPartName)
{
	return ModelFunc::Instance().getDescriptionParam(strPartName).partInfoStage;
}
//设置部件分级信息
int CADModel::SetPartInfoStage(QString strPartName, QString strValue)
{
	auto desParams = ModelFunc::Instance().getDescriptionParam(strPartName);
	desParams.partInfoStage = strValue;
	return ModelFunc::Instance().setDescriptionParam(strPartName, desParams);
}
// 获取部件来源信息
QString CADModel::GetPartInfoSource(QString strPartName)
{
	return ModelFunc::Instance().getDescriptionParam(strPartName).partInfoSource;
}
//设置部件来源信息
int CADModel::SetPartInfoSource(QString strPartName, QString strValue)
{
	auto desParams = ModelFunc::Instance().getDescriptionParam(strPartName);
	desParams.partInfoSource = strValue;
	return ModelFunc::Instance().setDescriptionParam(strPartName, desParams);
}
// 获取部件类型信息:翼、整流罩、壳体、储箱、边条翼等部件类型
QString CADModel::GetPartInfoType(QString strPartName)
{
	return ModelFunc::Instance().getDescriptionParam(strPartName).partInfoType;
}
//设置部件类型信息
int CADModel::SetPartInfoType(QString strPartName, QString strValue)
{
	auto desParams = ModelFunc::Instance().getDescriptionParam(strPartName);
	desParams.partInfoType = strValue;
	return ModelFunc::Instance().setDescriptionParam(strPartName, desParams);
}
// 获取部件结构信息:结构舱段
QString CADModel::GetPartInfoStruct(QString strPartName)
{
	return ModelFunc::Instance().getDescriptionParam(strPartName).partInfoStruct;
}

//获取部件描述信息
QStringList CADModel::GetPartInfoStructSet()
{
	QStringList StructList;
	for (auto it : ModelFunc::Instance().getinstanceSets())
	{
		StructList.append(it.infoProp.partInfoStruct);
	}
	return StructList;
}
//设置部件结构信息
int CADModel::SetPartInfoStruct(QString strPartName, QString strValue)
{
	auto desParams = ModelFunc::Instance().getDescriptionParam(strPartName);
	desParams.partInfoStruct = strValue;
	return ModelFunc::Instance().setDescriptionParam(strPartName, desParams);
}
//获取部件等效厚度
double CADModel::GetPartEqThickness(QString strPartName)
{
	return ModelFunc::Instance().getEquivalentThickness(strPartName);
}
//设置部件等效厚度
int CADModel::SetPartEqThickness(QString strPartName, double strValue)
{
	return ModelFunc::Instance().setEquivalentThickness(strPartName, strValue);;
}

/**
 * @brief 修改产品名
 * @param
 * - strPartName当前名
 * - newName 新名
 * @return
 */

int CADModel::ChangePartName(QString strPartName, QString newname)
{
	if (!ModelFunc::Instance().renamePart(strPartName, newname))
	{
		return -1;
	}
	return 0;
}

/**
 * @brief 保存part文件
 * @param
 * - strPartName 保存文件路径
 * @return 0 保存成功
 */
int CADModel::SavePartFile(QString strPartName)
{
	if (!ModelFunc::Instance().exportInstance(strPartName))
	{
		return -1;
	}
	return 0;
}

/**
 * @brief 更新part构造
 * @param
 * - strPartName 指定part名
 * @return 0 更新成功
 */
int CADModel::UpdatePart(QString strPartName)
{
	if (!ModelFunc::Instance().updateShape(strPartName))
	{
		return -1;
	}
	return 0;
}




// 获取部件描述信息
QString CADModel::GetPartDefinition(QString strPartName)
{
	return ModelFunc::Instance().getDescriptionParam(strPartName).partInfoDescription;
}
//设置部件描述信息
int CADModel::SetPartDefinition(QString strPartName, QString description)
{
	auto desParams = ModelFunc::Instance().getDescriptionParam(strPartName);
	desParams.partInfoDescription = description;
	return ModelFunc::Instance().setDescriptionParam(strPartName, desParams);
}

/**
 * @brief 更新显示
 * @param
 * @return
 */
int CADModel::ReframeViewer()
{
	return 0;
}

/**
 * @brief 生成网格
 * @param
 * - meshPath 网格导出路径
 * - segAccuracy 网格切分精度，如0.1标识以100mm为特称长度，100*0.1为网格网格特征长度
 * @return
 */
int CADModel::MeshExport(const QString& meshPath,double segAccuracy)
{
	return ModelFunc::Instance().generateMesh(meshPath,segAccuracy);
}
/**
 * @brief stp生成网格
 * @param
 * - stpFile  stp文件路径
 * - meshPath 网格导出路径
 * - segAccuracy 网格切分精度，如0.1标识以100mm为特称长度，100*0.1为网格网格特征长度
 * @return
 */
int CADModel::MeshExport(const QString& stpFile, const QString& meshPath, double segAccuracy)
{
	return ModelFunc::Instance().generateMesh(stpFile,meshPath, segAccuracy);
}

/**
 * @brief TopoDS_Shape直接生成生成网格
 * @param
 * - meshPath 网格导出路径
 * - meshAccuracy 所有部件网格切分精度，first：Id second ：网格精度;如0.1标识以100mm为特称长度，100*0.1为网格网格特征长度
 * @return
 */
int CADModel::MeshExport(const QString& meshPath, const QVector<QPair<QString, double>>& meshAccuracy,bool isSolid)
{
	return ModelFunc::Instance().generateMesh(meshPath, meshAccuracy, isSolid);
}


/**
 * @brief  装配质量特性
 * @param mps 装配体质量数组
 * @return 求和
 */
MassProperty CADModel::AssembleMassProperty(std::vector<MassProperty> MP)
{
	MassProperty amp;

	int NN = MP.size();
	if (NN == 0)
		return amp;

	// assert
	for (int i = 0; i < NN; i++)
	{
		if (MP[i].Mass <= 0)
			MP[i].Mass = 1e-8;
		if (MP[i].V <= 0)
			MP[i].V = 1e-8;
	}

	// 求组合体质心
	double sigma_mixi = 0.0;
	double sigma_miyi = 0.0;
	double sigma_mizi = 0.0;
	for (int i = 0; i != NN; i++)
	{
		amp.Area = amp.Area + MP[i].Area;
		amp.V = amp.V + MP[i].V;
		amp.Mass = amp.Mass + MP[i].Mass;
		sigma_mixi = sigma_mixi + MP[i].Mass * MP[i].Xc;
		sigma_miyi = sigma_miyi + MP[i].Mass * MP[i].Yc;
		sigma_mizi = sigma_mizi + MP[i].Mass * MP[i].Zc;
	}
	amp.Xc = sigma_mixi / amp.Mass;
	amp.Yc = sigma_miyi / amp.Mass;
	amp.Zc = sigma_mizi / amp.Mass;
	amp.Density = amp.Mass / amp.V;

	//质量块在全局坐标系下的惯性矩和惯性积
	double* IXX = new double[NN];
	double* IYY = new double[NN];
	double* IZZ = new double[NN];
	double* IXY = new double[NN];
	double* IYZ = new double[NN];
	double* IZX = new double[NN];
	double	alpha = 0, beta = 0;
	for (int i = 0; i != NN; i++)
	{
		alpha = acos(MP[i].ix / sqrt(pow(MP[i].ix, 2) + pow(MP[i].iy, 2) + pow(MP[i].iz, 2)));
		if (cos(alpha) != 0)
			beta = acos(MP[i].jy / sqrt(pow(MP[i].jx, 2) + pow(MP[i].jy, 2) + pow(MP[i].jz, 2)) / cos(alpha));
		else
			beta = acos(MP[i].jz / sqrt(pow(MP[i].jx, 2) + pow(MP[i].jy, 2) + pow(MP[i].jz, 2)));
		if (MP[i].iy == 0.0)
			alpha = 3.141592653589793;
		else if (MP[i].iy > 0.0)
			alpha = -alpha;
		if (MP[i].iz == 0.0)
			beta = 3.141592653589793;
		else if (MP[i].iz > 0.0)
			beta = -beta;
		IXX[i] = MP[i].Ixx * pow(cos(alpha), 2) + MP[i].Iyy * pow(sin(alpha), 2) - MP[i].Ixy * sin(2 * alpha);
		IYY[i] = MP[i].Ixx * pow(sin(alpha) * cos(beta), 2) + MP[i].Iyy * pow(cos(alpha) * cos(beta), 2) + MP[i].Izz * pow(sin(beta), 2) + MP[i].Ixy * sin(2 * alpha) * pow(cos(beta), 2) - MP[i].Iyz * cos(alpha) * sin(2 * beta) + MP[i].Izx * sin(alpha) * sin(2 * beta);
		IZZ[i] = MP[i].Ixx * pow(sin(alpha) * sin(beta), 2) + MP[i].Iyy * pow(cos(alpha) * sin(beta), 2) + MP[i].Izz * pow(cos(beta), 2) + MP[i].Ixy * sin(2 * alpha) * pow(cos(beta), 2) - MP[i].Iyz * cos(alpha) * sin(2 * beta) + MP[i].Izx * sin(alpha) * sin(2 * beta);
		IXY[i] = -MP[i].Ixx * sin(2 * alpha) * cos(beta) / 2 + MP[i].Iyy * sin(2 * alpha) * cos(beta) / 2 - MP[i].Ixy * cos(2 * alpha) * cos(beta) - MP[i].Iyz * sin(alpha) * sin(beta) - MP[i].Izx * cos(alpha) * sin(beta);
		IYZ[i] = -MP[i].Ixx * sin(2 * beta) * pow(sin(alpha), 2) / 2 - MP[i].Iyy * sin(2 * beta) * pow(cos(beta), 2) / 2 + MP[i].Izz * sin(2 * beta) / 2 - MP[i].Ixy * sin(2 * beta) * sin(2 * alpha) / 2 - MP[i].Iyz * cos(2 * beta) * cos(alpha) + MP[i].Izx * cos(2 * beta) * sin(alpha);
		IZX[i] = MP[i].Ixx * sin(2 * alpha) * sin(beta) / 2 - MP[i].Iyy * sin(2 * alpha) * sin(beta) / 2 + MP[i].Ixy * cos(2 * alpha) * sin(beta) - MP[i].Iyz * sin(alpha) * cos(beta) - MP[i].Izx * cos(alpha) * cos(beta);
	}

	// 求惯性矩和惯性积
	for (int i = 0; i != NN; i++)
	{
		amp.Ixx = amp.Ixx + IXX[i] + MP[i].Mass * (MP[i].Yc * MP[i].Yc + MP[i].Zc * MP[i].Zc);
		amp.Iyy = amp.Iyy + IYY[i] + MP[i].Mass * (MP[i].Xc * MP[i].Xc + MP[i].Zc * MP[i].Zc);
		amp.Izz = amp.Izz + IZZ[i] + MP[i].Mass * (MP[i].Yc * MP[i].Yc + MP[i].Xc * MP[i].Xc);
		amp.Ixy = amp.Ixy + IXY[i] - MP[i].Mass * MP[i].Xc * MP[i].Yc;
		amp.Iyz = amp.Iyz + IYZ[i] - MP[i].Mass * MP[i].Yc * MP[i].Zc;
		amp.Izx = amp.Izx + IZX[i] - MP[i].Mass * MP[i].Zc * MP[i].Xc;
	}
	amp.Ixx = amp.Ixx - amp.Mass * (amp.Yc * amp.Yc + amp.Zc * amp.Zc);
	amp.Iyy = amp.Iyy - amp.Mass * (amp.Xc * amp.Xc + amp.Zc * amp.Zc);
	amp.Izz = amp.Izz - amp.Mass * (amp.Xc * amp.Xc + amp.Yc * amp.Yc);
	amp.Ixy = amp.Ixy + amp.Mass * amp.Xc * amp.Yc;
	amp.Iyz = amp.Iyz + amp.Mass * amp.Yc * amp.Zc;
	amp.Izx = amp.Izx + amp.Mass * amp.Zc * amp.Xc;

	// 求主惯性矩
	double* I = new double[3 * 3];
	I[0] = amp.Ixx;	I[1] = amp.Ixy;	I[2] = amp.Izx;
	I[3] = amp.Ixy;	I[4] = amp.Iyy;	I[5] = amp.Iyz;
	I[6] = amp.Izx;	I[7] = amp.Iyz;	I[8] = amp.Izz;

	double* Eig = new double[3];
	double* EigV = new double[9];
	double eps = 0.000001;

	Eig_JacobiJ(3, I, Eig, EigV, eps);

	amp.M1 = Eig[0];
	amp.M2 = Eig[1];
	amp.M3 = Eig[2];

	amp.M1ox = EigV[0];	amp.M1oy = EigV[3];	amp.M1oz = EigV[6];
	amp.M2ox = EigV[1];	amp.M2oy = EigV[4];	amp.M2oz = EigV[7];

	delete[] IXX;
	delete[] IYY;
	delete[] IZZ;
	delete[] IXY;
	delete[] IYZ;
	delete[] IZX;
	delete[] Eig;
	delete[] EigV;
	delete[] I;

	return amp;
}

std::vector<ConflictsInfo> CADModel::EvaluateConflicts()
{
	return std::vector<ConflictsInfo>();

}

/**
 * @brief 计算质量
 * @param

 * @return
 */
void CADModel::Eig_JacobiJ(int n, double* Matrix, double* Eig, double* EigV, double eps)
{
	//	定义各临时变量
	int i = 0, j = 0, p = 0, q = 0, u = 0, w = 0, t = 0, s = 0;
	double ff = 0, fm = 0, cn = 0, sn = 0, omega = 0, x = 0, y = 0, d = 0;

	//	备份原矩阵
	double* a = new double[n * n];
	for (i = 0; i != n * n; i++)
		a[i] = Matrix[i];

	for (i = 0; i <= n - 1; i++)
	{
		EigV[i * n + i] = 1.0;
		for (j = 0; j <= n - 1; j++)
			if (i != j) EigV[i * n + j] = 0.0;
	}
	ff = 0.0;
	for (i = 1; i <= n - 1; i++)
		for (j = 0; j <= i - 1; j++)
		{
			d = a[i * n + j];
			ff = ff + d * d;
		}
	ff = sqrt(2.0 * ff);

loop0:
	ff = ff / (1.0 * n);

loop1:
	for (i = 1; i <= n - 1; i++)
		for (j = 0; j <= i - 1; j++)
		{
			d = fabs(a[i * n + j]);
			if (d > ff)
			{
				p = i;
				q = j;
				goto loop;
			}
		}
	if (ff < eps)
	{
		for (i = 0; i != n; i++)
			Eig[i] = a[i * n + i];
		delete[] a;
		return;
	}
	goto loop0;

loop:
	u = p * n + q; w = p * n + p; t = q * n + p; s = q * n + q;
	x = -a[u]; y = (a[s] - a[w]) / 2.0;
	omega = x / sqrt(x * x + y * y);
	if (y < 0.0)
		omega = -omega;
	sn = 1.0 + sqrt(1.0 - omega * omega);
	sn = omega / sqrt(2.0 * sn);
	cn = sqrt(1.0 - sn * sn);
	fm = a[w];
	a[w] = fm * cn * cn + a[s] * sn * sn + a[u] * omega;
	a[s] = fm * sn * sn + a[s] * cn * cn - a[u] * omega;
	a[u] = 0.0; a[t] = 0.0;
	for (j = 0; j <= n - 1; j++)
		if ((j != p) && (j != q))
		{
			u = p * n + j;
			w = q * n + j;
			fm = a[u];
			a[u] = fm * cn + a[w] * sn;
			a[w] = -fm * sn + a[w] * cn;
		}
	for (i = 0; i <= n - 1; i++)
		if ((i != p) && (i != q))
		{
			u = i * n + p; w = i * n + q;
			fm = a[u];
			a[u] = fm * cn + a[w] * sn;
			a[w] = -fm * sn + a[w] * cn;
		}
	for (i = 0; i <= n - 1; i++)
	{
		u = i * n + p;
		w = i * n + q;
		fm = EigV[u];
		EigV[u] = fm * cn + EigV[w] * sn;
		EigV[w] = -fm * sn + EigV[w] * cn;
	}
	goto loop1;
}

