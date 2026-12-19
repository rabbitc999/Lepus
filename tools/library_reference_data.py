"""标准库参考手册的人工维护说明；声明与重载由 library_reference.py 从源码读取。"""

MODULES = {
    'std::core': ('核心库', '自动加载，无需 import。错误输出包装和浮点去尾零由 Lepus 实现；LLVM 构建的标准流直连运行时与 libc，显式执行步数限制保留宿主回退。标准库失败返回统一为 Result<T, Error>，具体错误实现 Error.toString()；文本诊断使用 MessageError，保留原始消息。String 提供字节查找、切片、替换、修剪、填充、连接、分割、ASCII 大小写与分类，以及严格 UTF-8 码点操作；普通方法返回独立值，字节索引与码点索引明确区分，详情见字符串方法文档。Option/Result 通过 match 或 isValue/isOk 分支处理；unwrap/expect 在失败分支触发 panic。浮点转整数向零截断，范围检查见各重载；字节编码默认小端。拥有值按值复制，引用的生命周期不得超过来源。惰性迭代器已并入本模块，无需 import：Iter<T> 的 next 消费游标，peek 缓存下一项而不丢弃；转换器惰性执行，collect/fold/count 等终结操作消费输入。sizeHint 返回下界和可选上界。iter/iterMut 引用源容器，intoIter 拥有值；借用有效性由借用检查器约束。repeat/cycle 可无限，须 take 等限制后才能收集。chars 当前按字节推进，不能把它当 Unicode 字素迭代器。'),
    'std::algorithms': ('通用算法', '需 import std::algorithms;；无冲突时使用短名，能从实参推导时省略泛型类型实参。Value 族由 Lepus 实现列表遍历与回调；sortValue 采用稳定索引归并并返回独立副本，shuffleValue 也返回副本。Reference 族直接操作连续存储，调用者保证 count 对应有效元素数；返回的引用不能越过缓冲区生命周期。Reference 排序比较使用 >；默认稳定插入排序，构建时 SIMPLE_SORT 可切换到不稳定希尔排序。二分查找要求已升序排列。'),
}

# 精确名称优先，其后由生成器读取源码注释或按同族接口补全。
BEHAVIOR = {
    'rangeEq':'构造包含起点和终点的值区间；整数和 char 直接计算，其他类型通过 NextValue<T> 迭代。match 区间模式仅支持整数和 char。',
    'nextValue':'使用接收者的游标状态、end 与 inclusive 产生下一项，并推进游标；返回 None 结束区间。',

    'sin':'计算正弦。', 'cos':'计算余弦。', 'tan':'计算正切。', 'asin':'计算反正弦，结果为弧度。', 'acos':'计算反余弦，结果为弧度。', 'atan':'计算反正切，结果为弧度。',
    'exp':'计算 e 的 value 次幂。', 'ln':'计算自然对数。', 'log10':'计算以 10 为底的对数。', 'pow':'计算 value 的 exponent 次幂。', 'sqrt':'计算平方根。', 'abs':'返回绝对值；泛型入口，整数最小值取负按位宽回绕，NaN 与负数零原样返回。', 'floor':'向负无穷取整。', 'ceil':'向正无穷取整。', 'round':'舍入到最近整数，中点远离零。', 'trunc':'向零截断小数部分。', 'fmod':'计算浮点余数，结果符号与被除数一致。', 'isNaN':'判断是否为 NaN。', 'isInf':'判断是否为正无穷或负无穷。', 'min':'返回实参中的较小值；泛型入口，接受任意数量实参，相等时取后者。', 'max':'返回实参中的较大值；泛型入口，接受任意数量实参，相等时取后者。', 'clamp':'将 value 限制在闭区间 [low,high]；low>high 时报运行错误。',
    'gcd':'计算实参的最大公约数；泛型入口，接受任意数量实参，结果非负。', 'lcm':'计算实参的最小公倍数；泛型入口，接受任意数量实参，任一实参为零给零，乘积回绕时报运行错误。', 'addMod':'计算 (left+right) mod modulus；modulus 不为正时报运行错误。', 'mulMod':'计算 (left×right) mod modulus，避免直接乘法的中间溢出；modulus 不为正时报运行错误。', 'powMod':'通过快速幂计算 base^exponent mod modulus；modulus 不为正时报运行错误。', 'isPrime':'判断整数是否为素数；内部加宽到 uint64 做七个底数的确定性 Miller-Rabin。', 'modInverse':'计算模乘逆元；模数不大于 1 或不互素时报运行错误。',
    'nowMs':'读取单调时钟毫秒计数。', 'nowNanos':'读取单调时钟纳秒计数。', 'twice':'返回 x×2。',
    'withSeed':'用固定 seed 创建随机数状态。', 'fromEntropy':'用宿主熵源播种随机数状态。', 'nextUInt64':'推进生成器并返回 64 位随机值。', 'nextInt':'返回 [minimum,maximum) 内的随机整数。', 'nextFloat64':'返回 [0,1) 内的随机浮点数。', 'nextRange':'返回 [minimum,maximum) 内的随机浮点数。', 'nextBool':'推进生成器并返回随机布尔值。',
    'isValue':'判断 Option 是否含 Value。', 'isNone':'判断 Option 是否为 None。', 'isOk':'判断 Result 是否为 Ok。', 'isErr':'判断 Result 是否为 Fail。', 'unwrap':'提取成功载荷；None/Fail 时 panic。', 'unwrapOr':'提取成功载荷；None/Fail 时返回 fallback。', 'expect':'提取成功载荷；None/Fail 时以 message 触发 panic。', 'error':'提取 Fail 载荷；Ok 时 panic。', 'transform':'成功时调用 mapper 转换载荷，失败分支保持不变。', 'andThen':'成功时调用返回同族 Option/Result 的 mapper，将结果展平。',
    'copy':'返回独立的值副本。', 'len':'返回当前元素数量。', 'isEmpty':'判断是否没有元素。', 'clear':'移除全部元素。', 'index':'读取 key 对应的元素，供下标语法调用。', 'iterator':'读取指定迭代位置；无元素时返回 None。', 'at':'读取从 0 开始的指定位置。', 'set':'将指定位置或共享槽替换为 value。', 'get':'读取共享槽当前值的副本。', 'swap':'原子替换共享槽并返回旧值。',
    'pushBack':'将 value 追加到尾部。', 'pushFront':'将 value 插入首部。', 'popBack':'移除尾部并返回 Option；空时 None。', 'popFront':'移除首部并返回 Option；空时 None。', 'peek':'查看下一项并保留该项供后续消费。', 'capacityValue':'返回固定容量。', 'available':'返回剩余可写容量。', 'withCapacity':'用指定 capacity 创建有界容器。',
    'fromBytes':'复制 bytes 为读取器自有存储。', 'position':'返回当前字节游标。', 'remaining':'返回游标后尚未消费的字节数。', 'size':'返回存储的总长度。', 'setBigEndian':'设置后续读取的大端/小端顺序。', 'skip':'前进 count 字节；失败返回 false 且游标不变。',
    'parseInt64':'严格解析有符号 64 位十进制整数。', 'parseUInt64':'严格解析无符号 64 位十进制整数。', 'parseFloat64':'解析 64 位浮点数并报告非法输入/溢出。', 'parseBool':'解析布尔文本并报告非法输入。',
    'find':'查找首个匹配项，返回下标或可选载荷；具体未找到表示见返回类型及模块约定。', 'rfind':'返回子串最后出现的字节下标；找不到为 -1。', 'contains':'判断是否包含目标值或匹配文本。', 'startsWith':'判断文本是否以 prefix 开始。', 'endsWith':'判断文本是否以 suffix 结束。', 'compare':'按字典序比较，返回 -1、0 或 1。', 'toUpper':'将 ASCII 小写字母转换成大写。', 'toLower':'将 ASCII 大写字母转换成小写。', 'trim':'去掉两端 ASCII 空白。', 'ltrim':'去掉左端 ASCII 空白。', 'rtrim':'去掉右端 ASCII 空白。', 'replace':'将所有 from 子串替换为 to；空 from 保留副本。', 'repeat':'重复给定值或文本；文本次数非正时为空串，迭代器版本为无限源。', 'padStart':'在左侧以 fill 补到 width 字节。', 'padEnd':'在右侧以 fill 补到 width 字节。', 'charAt':'读取 index 位置的字节，需处于有效 UTF-8 边界。', 'split':'按 separator 分割，空分隔符把整串作为一项。', 'join':'用 separator 连接 parts。',
    'extension':'返回路径的扩展名。', 'fileName':'返回路径末尾文件名。', 'normalize':'返回宿主规则下的规范化路径字符串。',
    'fullMatch':'判断整个 text 是否匹配模式。', 'compile':'编译正则模式；失败返回 Fail(Invalid)。', 'capture':'提取首次匹配的 group 捕获组。', 'replaceFirst':'替换首次正则匹配。', 'replaceAll':'替换全部正则匹配。',
    'isValid':'判断共享文档是否仍有效。', 'kind':'返回节点类型编号。', 'isNull':'判断是否为 null/NULL。', 'isBool':'判断是否为布尔节点。', 'isInt':'判断是否为整数节点。', 'isFloat':'判断是否为浮点节点。', 'isString':'判断是否为字符串节点。', 'isArray':'判断是否为数组节点。', 'isObject':'判断是否为对象/表节点。', 'isTable':'判断是否为表/对象节点。', 'isDateTime':'判断是否为日期时间节点。', 'asBool':'以 Option/Result 提取布尔值，类型不符走失败分支。', 'asInt':'提取整数值；具体转换规则见所属类型。', 'asFloat64':'提取浮点值，也接受整数节点。', 'asString':'提取不含零字节的字符串；否则 None。', 'asBytes':'提取字符串的原始字节，包括零字节。', 'asDateTime':'提取日期时间的文本表示。', 'findBytes':'按原始字节键查找成员，失败 None。', 'keyAt':'按成员位置读取文本键；不适用时 None。', 'keyBytesAt':'按成员位置读取原始字节键。', 'dump':'将节点序列化为文本。',
    'zeros':'创建指定大小并以 T 的默认值填充。', 'fromArray':'从连续数组复制元素；带 count 的重载由调用者保证有效范围。', 'toArray':'复制成由调用者作用域管理的独立运行时数组。', 'dot':'计算等长向量的点积。', 'norm':'返回向量欧氏范数。', 'normSquared':'返回实部平方加虚部平方。', 'normalized':'返回单位向量；零向量报错。', 'add':'计算逐项相加或追加元素，具体操作取决于所属类型。', 'subtract':'返回等维数据逐项相减的结果。', 'scale':'返回各分量乘以 factor 的新值。', 'leftAdd':'实现左操作数加法接口。', 'leftSub':'实现左操作数减法接口。', 'leftMul':'实现左操作数乘法接口。', 'leftDiv':'实现左操作数除法接口。', 'identity':'创建单位矩阵。', 'column':'复制指定列为向量。', 'transpose':'返回转置矩阵。', 'multiply':'进行矩阵乘法。', 'apply':'计算矩阵与向量的乘积。', 'solve':'解线性方程组，返回独立解向量；奇异或维度不符时报错。', 'conjugate':'返回虚部取反的共轭复数。',
    'luDecompose':'计算带主元置换的 LU 分解。', 'lurDecompose':'计算 LUR 分解结果。', 'symmetricEigen':'计算实对称矩阵的特征分解。', 'svd':'计算奇异值分解。', 'jordan2':'计算 2×2 矩阵的 Jordan 分解。', 'diagonalize2':'将可对角化的实数 2×2 矩阵对角化；不满足条件时报错。',
    'derivative':'用中心差分近似 function 在 x 的导数。', 'integrateSimpson':'用复合 Simpson 法近似定积分。', 'bisect':'在括根区间内二分求根。', 'rk4Step':'执行一次四阶 Runge-Kutta 更新。', 'newton':'从 initial 开始迭代 Newton 求根。', 'solveOdeEuler':'用 Euler 法求解标量初值问题并返回采样列表。', 'solveOdeRK4':'用四阶 RK 法求解标量初值问题并返回采样列表。',
    'dft':'计算离散傅里叶正变换。', 'idft':'计算归一化离散傅里叶逆变换。', 'fft':'计算基 2 快速傅里叶正变换。', 'ifft':'计算归一化基 2 快速傅里叶逆变换。',
    'stats':'返回当前分配器的活动字节、活动块及峰值统计。',
    'processRun':'通过 shell 启动读取管道，返回进程句柄。', 'processRead':'读取进程管道的输出文本。', 'processClose':'关闭管道并等待进程，返回宿主状态码。', 'system':'同步执行 shell 命令并返回宿主状态码。',
    'waitFor':'最多等待 millis 毫秒，完成并回收目标返回 true，超时返回 false；超时不取消目标，目标失败传播原始诊断。', 'tryWait':'不阻塞地尝试等待并回收目标，尚未完成返回 false；目标失败传播原始诊断。', 'current':'返回当前线程的 Thread 句柄。', 'parent':'返回创建当前任务的父线程 Thread 句柄。', 'wait':'等待并回收目标线程，失败时保留原始诊断。', 'sendThread':'向指定线程投递 T 类型的值副本。', 'receiveThread':'等待当前线程的一条 T 类型消息。',
    'everyNanos':'创建纳秒周期的停止态定时器。', 'everyMillis':'创建毫秒周期的停止态定时器。', 'start':'启动定时器。', 'stop':'停止定时器，保留句柄。',
    'mysql':'连接 MySQL，返回带打开状态及错误信息的 Database。', 'maria':'连接 MariaDB，驱动标识为 mariadb，客户端 ABI 与 MySQL 兼容。', 'local':'使用本机默认 MySQL 配置连接 database。', 'sqlite':'打开文件 SQLite 或 :memory: 内存库。', 'postgres':'使用 libpq 连接串/URI 打开 PostgreSQL。', 'sqlServer':'使用 ODBC 连接选项打开 SQL Server。', 'odbc':'使用 Unicode ODBC 连接选项打开数据源。', 'exec':'执行 SQL，复制最后一条语句的结果并返回 ResultSet。', 'execOk':'执行 SQL 并仅返回是否成功。', 'scalar':'读取结果首行首列的文本表示。', 'count':'读取结果首行首列的整数表示。', 'hasTable':'检查指定表是否存在。', 'affectedRows':'返回连接最近操作的影响行数。', 'backendName':'返回驱动标识字符串。', 'lastError':'返回连接/网络操作最近的错误文本。', 'isOpen':'判断连接或监听器是否已打开。', 'isNumber':'判断单元格是否为整数或实数。', 'asReal':'将单元格转换为实数。', 'text':'返回单元格的文本表示。', 'rowCount':'返回结果行数。', 'colCount':'返回结果列数。', 'columnName':'按列下标读取列名。', 'columnIndex':'按列名查找列下标。', 'intAt':'读取指定单元格的整数表示。', 'realAt':'读取指定单元格的实数表示。', 'textAt':'读取指定单元格的文本表示。', 'render':'将结果集渲染为文本表格。', 'pad':'按显示宽度补齐单元格文本。', 'displayWidth':'估算文本表格显示宽度；ASCII/双字节按 1，三/四字节编码按 2。', 'intLiteral':'生成整数 SQL 字面量。', 'realLiteral':'生成实数 SQL 字面量。', 'quote':'生成带单引号的 SQL 字符串字面量，按驱动处理反斜杠。',
    'listen':'绑定本机地址并开始监听，返回监听器。', 'accept':'接受一条 TCP 连接，可指定等待超时。', 'localPort':'返回实际绑定的本地端口。', 'status':'返回最近一次网络读取状态码。', 'receiveLine':'读取一行网络文本；空串时检查 status。', 'connect':'连接远端 TCP/HTTP 服务。', 'fetch':'发出 HTTP GET 并返回响应。', 'submit':'提交 HTTP 请求体并返回响应。', 'exchange':'发送构造后的 HTTP 请求并解析响应。', 'readAll':'持续读取 HTTP 响应原始文本。', 'header':'按名称查找响应头。', 'isSuccess':'判断 HTTP 状态码是否位于 200..299。', 'httpScheme':'返回 URL 的协议部分。', 'parseUrl':'拆分 HTTP URL 的主机、端口和请求路径。', 'buildRequest':'构造 HTTP 请求报文。', 'parseResponse':'解析原始 HTTP 响应报文。',
    'reset':'清空对象的历史状态或分配状态，具体资源规则见模块约定。', 'predict':'按运动模型执行预测更新。', 'correct':'根据观测执行校正更新。', 'pose':'读取当前二维位姿副本。', 'addPolar':'将测距/角度按 origin 位姿变换到世界坐标并追加。', 'centroid':'计算点集质心。', 'nearestDistance':'返回查询点到点集的最小距离。', 'transformed':'按 pose 刚体变换并返回新点云。', 'voxelDownsample':'按 cellSize 网格降采样并返回新点云。', 'radiusOutlierFilter':'保留 radius 内满足邻居数量要求的点，返回新点云。',
}

ITER = {
    'fromIterator':'复制实现 Iterator<T> 的来源值，建立可组合的独立惰性游标；不会消费来源变量。',

    'next':'消费并返回下一项，当前无项时 None。', 'sizeHint':'返回剩余数量下界及可选上界；未知上界为 None。', 'intIter':'构造半开整数区间 [start,stop) 的惰性迭代器，步长不能为零。', 'fromRange':'将核心整数 range 转为通用 Iter。', 'fromState':'复制实现 IterNext<T> 的状态值到专有存储，返回 Iter<T>。', 'fromList':'用列表值构造迭代器。', 'listIntoIter':'取得拥有列表值的迭代器。', 'listIter':'取得只读元素引用的迭代器。', 'listIterMut':'取得可写元素引用的迭代器。', 'setIntoIter':'取得集合值的迭代器。', 'setIter':'借用集合构造迭代器：把元素快照进迭代器状态，来源集合保持不变；迭代器本身仍是一次性消费。', 'mapIntoIter':'取得映射键值对的迭代器。', 'mapIter':'借用映射构造键值对元组迭代器：把键值对快照进迭代器状态，来源映射保持不变；迭代器本身仍是一次性消费。', 'fromSpan':'从连续存储视图构造迭代器。', 'map':'惰性调用 mapper，将 T 转成 U。', 'filter':'惰性保留 predicate 为真的项。', 'collect':'消费迭代器，收集到独立 List。', 'fold':'从 initial 开始按顺序累积。', 'tryFold':'累积到首个 Fail 时短路返回，否则 Ok。', 'filterMap':'调用返回 Option 的 mapper，只输出 Value。', 'mapWhile':'转换元素，遇到首个 None 时结束。', 'scan':'以可变状态调用回调，产生 Option 输出。', 'inspect':'遍历时先执行观察回调，再输出原项。', 'enumerate':'给每项附加从 0 开始的序号。', 'zip':'将两个源配对，较短源结束时终止。', 'chain':'先输出第一源，再输出第二源。', 'rev':'产生逆序结果；实现会缓冲输入，不能用于无限源。', 'cycle':'循环输出源的缓冲副本；空源保持为空。', 'skip':'丢弃前 count 项。', 'take':'最多输出前 count 项。', 'skipWhile':'在前缀谓词为真期间丢弃，之后输出全部剩余项。', 'takeWhile':'输出谓词为真的前缀，消费使谓词失败的那一项。', 'peekingTakeWhile':'分离满足谓词的前缀与剩余迭代器，失败项保留在剩余部分。', 'stepBy':'按指定步长抽取元素，步长必须为正。', 'fuse':'一旦 next 返回 None，后续始终 None。', 'nth':'消费到从 0 开始的第 index 项，返回 Option。', 'last':'消费全部剩余项并返回最后一项。', 'find':'消费到首个 predicate 为真的项并返回 Option。', 'findMap':'转换并返回首个 Value。', 'all':'消费并判断是否全部满足谓词，空源为 true。', 'any':'消费并判断是否存在满足谓词的项，空源为 false。', 'count':'消费并返回项数。', 'countIter':'消费并返回项数。', 'forEach':'逐项调用 action 并消费迭代器。', 'sameItems':'逐项比较两个源的值及长度是否一致。', 'chars':'按字符串字节构造 char 迭代器，非 Unicode 字素切分。', 'repeat':'构造无限重复 value 的源，通常搭配 take。',
}

PARAMETERS = dict(line='用于诊断的源码行号', value='输入值或写入的新值', values='参与操作的元素序列', text='输入文本，位置与长度通常按字节', bytes='输入或输出字节存储', bigEndian='true 为大端，false 为小端', count='元素或字节数量，具体单位见行为说明', length='有效长度', index='从 0 开始的位置', position='目标绝对位置', key='查找键或下标', data='连续存储的首元素引用，调用者保证范围有效', condition='待验证的布尔条件', message='诊断文本或消息载荷', fallback='失败/空值分支的替代值', mapper='转换回调，签名决定输入和输出类型', predicate='判断回调，返回 bool', action='逐项执行的回调', source='输入游标、存储或事件来源值', state='初始状态值', left='左操作数或区间左端', right='右操作数或区间右端', low='闭区间下界', high='闭区间上界', start='起始值', stop='不包含的终止值', step='步长或时间增量', initial='迭代/累积初值', begin='积分起点', end='积分终点', seed='随机种子', handle='本模块创建且仍有效的宿主句柄', minimum='包含的下界', maximum='不包含的上界', base='幂底数', exponent='指数', modulus='模数', function='数值算法回调', x='输入横坐标/标量', y='输入纵坐标', tolerance='收敛误差容限', maxIterations='最大迭代次数', intervals='积分子区间数', derivative='导数或变化率回调', time='当前时间，秒', initialTime='初始时间', initialValue='初始状态值', rate='变化率回调', steps='更新步数', offset='字节偏移或 seek 相对位移', origin='定位基准或坐标原点', path='文件/数据库路径', mode='宿主文件打开模式', command='交给宿主 shell 的命令文本', process='进程管道句柄', parts='待拼接文本列表', separator='分隔文本', needle='待查找子串', prefix='前缀', suffix='后缀', width='目标字节宽度或定宽字段大小', fill='填充字节', pattern='正则模式', replacement='正则替换文本', group='捕获组编号，0 为完整匹配', host='主机名或 IP 地址', port='端口号', timeoutMs='超时时间，毫秒', backlog='监听待接受队列长度', maxBytes='最多接收字节数', url='HTTP URL，仅支持 http://', body='HTTP 正文', headers='HTTP 头部信息', method='HTTP 方法', raw='原始报文文本', name='名称', hostName='主机名', user='数据库用户名', password='数据库连接密码', database='数据库名', options='后端连接选项/连接串', sql='SQL 语句文本，可包含多条语句', table='表名', row='从 0 开始的行下标', col='从 0 开始的列下标', column='列下标或列名', escapeBackslash='是否对反斜杠进行 MySQL 风格转义', capacity='容器的最大元素数量', factor='缩放因子', other='另一操作数', n='向量长度或矩阵阶数', rows='矩阵行数', cols='矩阵列数', rhs='线性方程右端', enabled='是否启用该选项', watermarkBytes='内存水位字节数，0 不按水位判断', callback='事件或任务回调', handler='同步处理函数', period='定时器周期', timer='事件/定时器句柄', thread='线程句柄或归属线程', task='无参数任务函数', arguments='回调参数值', milliseconds='毫秒数', angle='角度，弧度', alpha='平滑系数', sample='新采样值', velocity='速度', dt='时间增量，秒', variance='方差', processVariance='过程噪声方差', measurementVariance='测量噪声方差', gyroWeight='陀螺仪融合权重', gyroRate='角速度，弧度/秒', observedAngle='观测角，弧度', kp='比例增益', ki='积分增益', kd='微分增益', outputLimit='输出限幅', integralLimit='积分限幅', target='目标值', measured='测量值', wheels='四轮位移', trackWidth='轮距，米', leverArm='底盘几何臂长，米', forwardSpeed='前向速度', steeringAngle='转向角，弧度', wheelbase='轴距，米', pose='二维位姿', motion='车体速度', yaw='航向角，弧度', forward='前向位移', lateral='侧向位移', deltaYaw='航向角增量，弧度', positionVariance='位置过程噪声方差', yawVariance='角度过程噪声方差', axis='观测轴：0=x，1=y，2=yaw', measurement='观测值', range='距离，米', cellSize='体素边长，米', radius='邻域半径，米', minimumNeighbors='保留点所需的最小邻居数量', interfaceId='接口类型 ID', args='实参列表', obj='实例接收者', style='格式化风格', first='第一分量', second='第二分量')

BEHAVIOR.update({
    'assert':'condition 为真时继续，为假时以指定诊断文本和可选行号触发 panic。',
    'range':'创建半开整数区间；正步长小于 stop，负步长大于 stop，步长不能为零。',
    'push':'将 value 追加到列表尾部。', 'insert':'在 index 之前插入 value。',
    'pop':'移除列表尾元素并返回值，空列表时报错。', 'remove':'删除指定位置或键的元素。',
    'indexOf':'返回首次出现的下标；未找到返回 -1。', 'has':'检查是否包含指定值或键。',
    'put':'写入 key 对应的 value，已有键被替换。', 'keyAt':'按遍历位置读取键。',
    'valAt':'按遍历位置读取值。',
    'isEmpty':'判断 Any 是否为空盒子，不公开内部执行期标签。',
    'getValue':'按接收上下文要求的类型取出拥有值，类型不匹配时报错。',
    'getReference':'按上下文要求的类型借用盒子内的值，引用受盒子生命周期约束。',
    'getOptional':'按上下文要求的类型获取可选引用，类型不匹配为 None。',
    'decompress':'将有效 lztext 二进制数据还原为文本；损坏时报运行错误。',
    'toString':'由实现者将当前值转换为文本，Formattable 重载接收 style。',
    'fileRead':'从已打开文件读取文本行。', 'fileWrite':'向文件写入文本并返回宿主状态/计数。',
    'fileEof':'检查文件是否到达 EOF。', 'fileClose':'关闭原生文件句柄并返回宿主状态码。',
    'from':'用首元素引用和长度创建非拥有 Span 视图。',
})
PARAMETERS.update(dict(amount='需要跳过或取得的元素数量',contentType='HTTP 正文媒体类型',destination='可写目标存储首地址',digits='十进制有效数字精度',divisor='除数',folder='按签名接收累积值与当前元素的折叠回调',format='格式模板，使用 {} 占位符',from_='被替换子串',i='从 0 开始的元素下标',imaginary='复数虚部',input='输入矩阵、信号或数据值',items='参与处理的列表元素',millis='毫秒数',real='复数实部',rest='后续变长实参',tableName='数据库表名',to='替换文本',vector='输入向量'))
PARAMETERS['from']='被替换的子串'
PARAMETERS.update(dict(desired='比较交换相等时写入的新值', expected='比较交换期望的当前值', lock='读写锁或互斥锁对象', work='无参任务入口函数'))
PARAMETERS.update(dict(a='第一个元素或顶点下标', b='第二个元素或顶点下标', reply='胶水回执结构，调用后槽位被写回'))

BEHAVIOR.update(dict(fileOpen='按路径和模式打开文件，返回 Result<File,Error>，失败为 Fail。',hash='返回输入值的哈希值，由实现者保持与相等性的一致性。',explicitConvert='由用户类型提供显式目标类型转换。',implicitConvert='由用户类型提供隐式目标类型转换。'))

# 补充经宿主实现核对的边界，避免把错误误写为 Result/默认返回值。
for key,extra in {
 'std::core':' Box<T> 独占堆上的一个值，由 Box<T>::newBox(value) 装箱。get 复制值，take 消耗盒并移出值；两者在空盒上触发断言。close 和作用域退出清理剩余值。List.pop 空列表报错，列表/集合/映射的按位置访问需有效下标。Set/Map 的 has/contains 返回 int64 的 0/1；List 的同名接口返回 bool。Any.getReference/getOptional 的 const/mut 由接收上下文决定，返回引用受盒子寿命限制。内存内建接受有效存储引用，字节计数不是元素数量。$assert(condition) 和 $assert(condition,message) 为宏调用，自动添加调用点行号，宏体自带分号。',
}.items():
 title,text=MODULES[key];MODULES[key]=(title,text+extra)
BEHAVIOR['zipValue']='按较短列表长度配对元素并返回元组列表，较长列表的多余元素忽略。'

PARAMETERS.update({'argument':'原始命令行参数。','days':'UTC 日期偏移天数。','delimiter':'单字节字段分隔符。','delta':'时间偏移秒数。','month':'月份，1 到 12。','option':'待登记的命令行选项。','padding':'是否输出 Base64 填充。','points':'Unicode 标量值列表。','seconds':'Unix 秒数。','uppercase':'是否输出大写十六进制。','year':'公历年份。'})
PARAMETERS.update({'whenTrue':'条件成立时取的分支值或无参回调',
                  'whenFalse':'条件不成立时取的分支值或无参回调'})

BEHAVIOR.update({
 'branch':'只读拆分传播值，Continue 产生成功载荷，Break 携带失败载荷。',
 'intoBranch':'在移动拥有值后拆分传播值，结果遵守成功与失败载荷的所有权规则。',
 'fromResidual':'静态地将匹配的传播载荷构造为当前函数的返回类型。',
 'ok':'成功时保留值，失败时明确丢弃错误信息并返回 None。',
 '__mapErrImpl':'只在失败时调用错误映射函数，成功值保持不变。',
 '__okOrImpl':'把 Option 的缺失转换为指定错误，错误参数按普通调用规则求值。',
 '__okOrElseImpl':'只在 Option 缺失时调用错误工厂。',
})

PARAMETERS['residual']='向当前函数返回类型传递的失败载荷。'

BEHAVIOR.update({'mapErr':'仅在失败时调用 mapper 转换错误类型，成功值保持不变。','okOr':'将 None 转为给定错误，error 按普通实参规则求值。','okOrElse':'只在 None 时调用错误工厂，成功分支不调用。'})

PARAMETERS.update({'error':'缺失时产生的错误值。','factory':'缺失时才调用的无参数错误工厂。'})


PARAMETERS.update(workers='固定工作线程数量，1..1024', nanos='正纳秒间隔', delta='原子累加的 int64 增量', jobs='跨线程静态任务通道', millis='等待毫秒数；-1 无限、0 非阻塞，waitFor 和 sleepFor 不接受负数', task='静态任务函数，参数由签名决定')
CONCURRENCY_BEHAVIOR = {
    'createWith':'创建隔离线程并在创建时复制初始参数，拒绝借用闭包和不可传递载荷。',
    'state':'查询任务状态：0 运行、1 成功、2 失败、3 已取消；不消费句柄。',
    'requestStop':'请求指定任务在运行时执行或等待安全点停止，不抢占阻塞宿主函数。',
    'stopRequested':'查询当前任务是否已收到协作停止请求。',
    'sleepFor':'可取消地睡眠非负毫秒数，成功返回 READY。',
    'waitResult':'收集完成结果和原始 error/trace，普通失败返回 FAILED，panic 继续传播。',
    'waitResultFor':'限时收集完成结果；超时不取消目标或消费句柄，-1 表示无限。',
    'receiveFor':'显式限时接收，只有 READY 时 value 有效；-1 无限、0 非阻塞。',
    'tryReceive':'立即尝试接收，未就绪返回 TIMEOUT，只有 READY 时读取 value。',
    'sendFor':'在截止时间内复制发送载荷，返回统一操作状态。',
    'trySend':'立即尝试复制发送，队列满返回 FULL。',
    'isReady':'操作状态为 READY 时返回 true。',
    'isValid':'定时源句柄非零时返回 true。',
    'post':'向当前运行的有界事件队列投递 tag/source，满或关闭返回对应状态。',
    'afterNanos':'创建立即开始计时的一次性纳秒定时源。',
    'afterMillis':'创建立即开始计时的一次性毫秒定时源；无效间隔返回无效定时源。',
    'everyNanos':'创建立即开始计时的周期纳秒定时源，错过周期合并。',
    'everyMillis':'创建立即开始计时的周期毫秒定时源，错过周期合并。',
    'start':'在当前线程组中创建任务并登记统一回收责任。',
    'add':'登记已创建线程的统一等待责任，结束后的线程组拒绝新任务。',
    'waitAll':'监测全部任务，发现普通失败就取消兄弟任务，全部回收后返回是否均成功。',
    'cancelAll':'请求全部工作任务停止；线程池同时关闭并丢弃未开始的任务。',
    'closeAndWait':'关闭任务队列，排空已提交任务并回收固定工作线程。',
    'submit':'向线程池提交静态任务；有界队列满时等待并监测工作线程失败。',
    'submitFor':'限时提交静态任务，超时不取消已接收任务；拒绝已关闭或失败的线程池。',
    'fetchAdd':'原子累加 int64 并返回旧值，溢出按 64 位回绕。',
    'closeInbox':'关闭当前任务邮箱并唤醒等待者；已排队消息仍可排空。',
}

PARAMETERS['tag']='宿主事件的整数标签。'
PARAMETERS.update(lower='定积分下界表达式', upper='定积分上界表达式', number='需要精确转换的数值', operand='待取负的表达式', order='导数或展开阶数，范围 0..1000', point='极限或展开中心表达式', variable='单个自变量的名称')

PARAMETERS.update(before='待替换的精确匹配文本', after='替换文本', cursor='仍有效的节点游标', directed='是否创建有向图', keepEmpty='是否保留分割产生的空项', tree='独立转换的源二叉树', vertexCount='非负顶点数量', weight='边权值')

PARAMETERS.update(field="模型中声明的字段名或列名。", descending="为 true 时按降序排列。", limit="最大返回行数，零表示不限制。", operation="动态 SQL 操作名称或 ipage 操作符编号，按入口声明区分。", query="需要配置或生成语句的查询对象引用。", statement="包含 SQL 和绑定参数的语句值。")

PARAMETERS.update(minimumCapacity='至少需要的元素槽数，必须非负。', length='目标有效元素数，必须非负。')

PARAMETERS.update(pointer="有元素类型的原始指针；调用方保证其分配与元素寿命有效。", capacity="原始存储的元素容量，必须非负。")
PARAMETERS.update(elements="按静态元素大小计算的指针偏移数量。", address="Lepus 逻辑字节地址；调用方保证布局与有效访问范围。")

PARAMETERS.update(dict(key_of='从元素提取分组键的回调', offset_minutes='当地时间相对 UTC 的有符号分钟数',
                       utc='UTC 民用日期和时间', level='日志严重性', fields='记录的字符串字段'))
