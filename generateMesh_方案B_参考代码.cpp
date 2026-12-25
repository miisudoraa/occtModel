/**
 * ===========================================================================
 * generateMesh 改造参考代码（GBK 统一版）
 * 
 * 核心思路：
 *   所有实例仍在同一个 gmsh 模型中，一次 generate(2)，输出一个文件。
 *   但在导入 shape 之前，先把同前缀的实例合并成一个 compound：
 *     - "翼1_1", "翼1_2", "翼1_3", "翼1_4" → 合并为 1 个 compound → 导入 gmsh
 *     - "body0"（无下划线）→ 自己单独 1 个 compound → 导入 gmsh
 *   最终 groupMap 的 key 是前缀（如 "翼1"），每个前缀对应一个 MeshPart。
 * 
 * 编码策略：统一使用 GBK（toStdString() / toLocal8Bit()），与原代码一致。
 * 
 * 注意：此文件仅作为参考，不修改本地源文件。
 * ===========================================================================
 */

// ========== 新增：辅助函数 ==========

/**
 * @brief 从 instanceId 中提取分组键（返回 GBK 编码的 std::string）
 * @param instanceId 实例标识，如 "翼1_1", "翼1_2", "body0"
 * @return 分组键（GBK 编码的 std::string），如 "翼1", "翼1", "body0"
 * 
 * 规则：
 *   - 如果 instanceId 包含 '_'，取 '_' 之前的部分作为分组键
 *   - 如果不包含 '_'，整个 instanceId 作为分组键（即自己一组）
 */
std::string getGroupKey(const QString& instanceId)
{
    int pos = instanceId.indexOf('_');
    if (pos != -1)
        return instanceId.left(pos).toStdString();   // toStdString() → GBK
    return instanceId.toStdString();                  // toStdString() → GBK
}


// ========== 改造后的 generateMesh 函数 ==========

int ModelFunc::generateMesh(const QString& meshPath, double segAccuracy)
{
    // 计算切分精度
    double PlaneSize = segAccuracy * 100;

    // ---- Step 1: 按前缀分组，同组实例的 shape 合并为一个 compound ----
    // groups: 分组键（GBK std::string） → 该组内所有 instance 的引用
    std::map<std::string, std::vector<const modelPartInstance*>> groups;
    for (const auto& inst : instanceSets)
    {
        if (inst.def == nullptr)
        {
            qWarning() << "instance def is nullptr";
            continue;
        }
        if (inst.def->shape.isEmpty())
        {
            qWarning() << inst.instanceId << " is empty";
            continue;
        }
        std::string key = getGroupKey(inst.instanceId);
        groups[key].push_back(&inst);
    }

    // ---- Step 2: 每组构建一个合并后的 compound，全部导入同一个 gmsh 模型 ----
    std::vector<TopoDS_Shape*> shapePtrs;
    std::map<std::string, std::vector<int>> groupMap;   // key 是 GBK 编码的 std::string

    if (!gmsh::isInitialized())
        gmsh::initialize();
    gmsh::option::setNumber("General.Terminal", 1);
    gmsh::model::add("assembly");

    for (const auto& [groupName, instances] : groups)
    {
        // ★ 构建一个大的 compound，把本组所有实例的所有 shape 都放进去
        TopoDS_Compound groupCompound;
        BRep_Builder bbuilder;
        bbuilder.MakeCompound(groupCompound);

        for (const auto* inst : instances)
        {
            // 先把该实例自身的 shape 合并成一个 compound
            TopoDS_Compound instCompound;
            BRep_Builder ibuilder;
            ibuilder.MakeCompound(instCompound);
            for (auto it : inst->def->shape)
            {
                if (it.IsNull())
                    continue;
                ibuilder.Add(instCompound, it);
            }
            // 施加该实例的位移变换
            TopoDS_Shape worldShape = instCompound.Located(toLocation(inst->position));
            // 加入本组的 compound
            bbuilder.Add(groupCompound, worldShape);
        }

        // 整组作为一个 shape 导入 gmsh
        TopoDS_Shape* shapePtr = new TopoDS_Shape(groupCompound);
        shapePtrs.push_back(shapePtr);

        gmsh::vectorpair localTags;
        gmsh::model::occ::importShapesNativePointer((void*)shapePtr, localTags, false);
        for (auto t : localTags)
        {
            if (t.first != 2)
                continue;
            // ★ 组内所有 surface tag 归入同一个 groupMap key（GBK 编码）
            groupMap[groupName].push_back(t.second);
        }
    }

    // ---- Step 3: 一次性生成网格（与原逻辑一致） ----
    gmsh::model::occ::synchronize();
    gmsh::option::setNumber("Mesh.CharacteristicLengthMin", PlaneSize);
    gmsh::option::setNumber("Mesh.CharacteristicLengthMax", PlaneSize * 1.8);
    gmsh::option::setNumber("Mesh.Optimize", 1);
    gmsh::option::setNumber("Mesh.OptimizeNetgen", 1);
    gmsh::model::mesh::generate(2);

    // ---- Step 4: 提取 mesh 按分组输出（与原逻辑一致，但 groupMap 的 key 变了） ----
    std::vector<MeshPart> meshParts;
    size_t partId = 1;
    for (const auto& g : groupMap)
    {
        MeshPart part;
        part.id = partId++;
        std::unordered_map<size_t, size_t> nodeMap;
        size_t faceId = 1;

        for (int surfaceTag : g.second)
        {
            // 提取节点
            std::vector<std::size_t> nodeTags;
            std::vector<double> coords;
            std::vector<double> params;
            gmsh::model::mesh::getNodes(nodeTags, coords, params, 2, surfaceTag, true, false);

            for (size_t i = 0; i < nodeTags.size(); i++)
            {
                size_t tag = nodeTags[i];
                if (nodeMap.count(tag))
                    continue;
                MeshPoint p;
                p.id = tag;
                p.x = coords[3 * i];
                p.y = coords[3 * i + 1];
                p.z = coords[3 * i + 2];
                part.nodes.push_back(p);
                nodeMap[tag] = part.nodes.size() - 1;
            }

            // 提取面
            std::vector<int> elementTypes;
            std::vector<std::vector<size_t>> elementTags;
            std::vector<std::vector<size_t>> elementNodeTags;
            gmsh::model::mesh::getElements(elementTypes, elementTags, elementNodeTags, 2, surfaceTag);

            for (size_t k = 0; k < elementTypes.size(); k++)
            {
                if (elementTypes[k] != 2)
                    continue;
                const auto& elemNodes = elementNodeTags[k];
                for (size_t i = 0; i < elemNodes.size(); i += 3)
                {
                    MeshFace face;
                    face.id = faceId++;
                    face.n1 = elemNodes[i];
                    face.n2 = elemNodes[i + 2];
                    face.n3 = elemNodes[i + 1];
                    part.faces.push_back(face);
                }
            }
        }
        meshParts.push_back(std::move(part));
    }

    gmsh::finalize();
    for (auto ptr : shapePtrs)
    {
        delete ptr;
    }
    shapePtrs.clear();

    if (writeMeshFile(meshPath, meshParts) != 0)
        return -1;

    return 0;
}


/**
 * ===========================================================================
 * 编码说明
 * ===========================================================================
 * 
 * getGroupKey 返回 std::string，内部用 toStdString() 转换，在 Windows MSVC 下
 * 产出 GBK 编码。groupMap 的 key 也是 std::string（GBK），与原代码第 491 行一致：
 *   groupMap[inst.instanceId.toStdString()].push_back(t.second);
 * 
 * 调试时 VS 可能显示"字符串中的字符无效"，这是调试器显示层面的问题，
 * 不影响实际运行和数据正确性。
 * ===========================================================================
 */