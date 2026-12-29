/**
 * @brief 记录一条编译期注解（`@OperatorDerive(接口)` / `@OperatorRight(接口)`）。
 * @param interface 接口名在名字池里的下标。
 * @param kind 1 = `@OperatorDerive`（关掉全部自动推导），2 = `@OperatorRight`（只关右向推导）。
 * @return 指令节点编号；接口名是否存在、是否真的参与自动推导、有没有重复写，
 *         都由登记阶段（`RegisterOperatorSwitches`）核对并报源码位置。
 */
int M_OperatorSwitchDirective(int interface, int kind)
{
    const int id = M_New(MNode::List, g_names[static_cast<std::size_t>(interface)]);
    g_nodes[static_cast<std::size_t>(id)].i = kind;
    return id;
}

/**
 * @brief 把一串编译期注解依次挂到同一个结构体声明上。
 * @param switches `M_OperatorSwitchDirective` 建立的指令节点列表。
 * @param declaration 目标结构体声明。
 * @return 带全部指令元数据的声明节点编号。
 */
int M_OperatorSwitchList(int switches, int declaration)
{
    for (const int directive : g_nodes[static_cast<std::size_t>(switches)].kids)
    {
        const auto &node = g_nodes[static_cast<std::size_t>(directive)];
        if (node.i == 1)
        {
            /* `@OperatorDerive(接口)`：关掉该接口的全部自动推导。 */
            g_nodes[static_cast<std::size_t>(declaration)].noReplace.push_back(node.s);
        }
        else
        {
            /* `@OperatorRight(接口)`：只关右向（右操作数当接收者）那一条推导。 */
            g_nodes[static_cast<std::size_t>(declaration)].noRight.push_back(node.s);
        }
    }
    return declaration;
}
