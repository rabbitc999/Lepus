"""编译器识别的应用层内建 API 的等价调用签名，不作为可导入的语言源码。"""

BUILTINS = {
    'std::core': ('source/semantics/boxing.cpp', '''
/** 输出格式化文本，返回过程状态；占位符和变长实参由编译器检查。 */
fn print(String format, Any args...) -> int64 ;
/** 输出格式化文本并换行。 */
fn println(String format, Any args...) -> int64 ;
/** 格式化写入标准错误流，不追加换行。 */
fn eprint(String format, Any args...) -> int64 ;
/** 格式化写入标准错误流并追加换行。 */
fn eprintln(String format, Any args...) -> int64 ;
/** 返回格式化的新字符串。 */
fn format(String format, Any args...) -> String ;
/** 输出一个字符。 */
fn putChar(char value) -> int64 ;
/** 调试暂停，提示写入标准错误；非交互输入立即返回。 */
fn pause() -> int64 ;
/** 读取下一项原文，输入项按空白分隔，不是整行。 */
fn inputLine() -> String ;
/** 读取下一项有符号整数。 */
fn inputInt() -> int64 ;
/** 读取下一项无符号整数。 */
fn inputUInt() -> uint64 ;
/** 读取下一项浮点数。 */
fn inputFloat() -> float64 ;
/** 读取下一项布尔值。 */
fn inputBool() -> bool ;
/** 读取下一项字符。 */
fn inputChar() -> char ;
/** 终止当前执行并报告 message。 */
fn panic(String message) -> int64 ;
/** 返回字符串字节长度、数组元素数量或容器长度。 */
fn len(Any value) -> int64 ;
/** 将可选可写引用转换成可写引用；None 无法转为有效引用。 */
fn toReference<T>(Option<T &mut> value) -> T &mut ;
/** 将可写引用封装成可选引用，不复制指向的对象。 */
fn toOptional<T>(T &mut value) -> Option<T &mut> ;
/** 按字节复制内存；调用者保证源与目标存储范围有效。 */
fn memcpy(char &mut destination, char &const source, int64 bytes) -> int64 ;
/** 按字节填充存储；调用者保证目标范围有效。 */
fn memset(char &mut destination, int64 value, int64 bytes) -> int64 ;
struct List<T> {
    List<T> copy(); fn push(T value) -> int64 ; fn insert(int64 index, T value) -> int64 ;
    fn at(int64 index) -> T ; fn pop() -> T ; fn remove(int64 index) -> int64 ;
    fn indexOf(T value) -> int64 ; fn contains(T value) -> bool ; fn has(T value) -> bool ;
    fn clear() -> int64 ; fn len() -> int64 ;
};
struct Set<T> {
    Set<T> copy(); fn add(T value) -> int64 ; fn has(T value) -> int64 ; fn contains(T value) -> int64 ;
    fn remove(T value) -> int64 ; fn at(int64 index) -> T ; fn clear() -> int64 ; fn len() -> int64 ;
};
struct Map<K,V> {
    Map<K,V> copy(); fn put(K key,V value) -> int64 ; fn has(K key) -> int64 ; fn contains(K key) -> int64 ;
    fn remove(K key) -> int64 ; fn keyAt(int64 index) -> K ; fn valAt(int64 index) -> V ; fn clear() -> int64 ; fn len() -> int64 ;
};
struct Any {
    Any copy(); fn isEmpty() -> bool ; fn clear() ; fn set(T value) -> int64 ;
    fn getValue() -> T ; fn getReference() -> T &mut ; fn getOptional() -> Option<T &mut> ;
};
/** 内建运算函数，等价于 left == right。 */
fn eq(T left,T right) -> bool ;
/** 内建运算函数，等价于 left != right。 */
fn ne(T left,T right) -> bool ;
/** 内建运算函数，等价于 left < right。 */
fn lt(T left,T right) -> bool ;
/** 内建运算函数，等价于 left <= right。 */
fn le(T left,T right) -> bool ;
/** 内建运算函数，等价于 left > right。 */
fn gt(T left,T right) -> bool ;
/** 内建运算函数，等价于 left >= right。 */
fn ge(T left,T right) -> bool ;
/** 内建运算函数，等价于 left + right，结果由运算符解析决定。 */
fn add(T left,U right) -> R ;
/** 内建运算函数，等价于 left - right。 */
fn sub(T left,U right) -> R ;
/** 内建运算函数，等价于 left * right。 */
fn mul(T left,U right) -> R ;
/** 内建运算函数，等价于 left / right。 */
fn div(T left,U right) -> R ;
/** 内建运算函数，等价于 left % right。 */
fn mod(T left,U right) -> R ;
/** 读取连续存储的第 index 项，相当于下标操作。 */
fn index(T &const data,int64 index) -> T ;
'''),
    'std::algorithms': ('source/semantics/boxing.cpp', '''
/** 返回升序排序副本，原列表保持不变。 */
fn sortValue<T>(List<T> items) -> List<T> ;
/** 线性查找，返回首个下标；未找到为 -1。 */
fn findValue<T>(List<T> items,T value) -> int64 ;
/** 在已升序排序的列表二分查找，未找到为 -1。 */
fn binarySearchValue<T>(List<T> items,T value) -> int64 ;
/** 返回参数中的最小值，至少一个实参。 */
fn minValue<T>(T first,T rest...) -> T ;
/** 返回参数中的最大值，至少一个实参。 */
fn maxValue<T>(T first,T rest...) -> T ;
/** 将 value 限制到闭区间 [low,high]。 */
fn clampValue<T>(T value,T low,T high) -> T ;
/** 判断全部元素是否满足谓词，空列表为 true。 */
fn allValue<T>(List<T> items,bool fn(T) predicate) -> bool ;
/** 判断是否有元素满足谓词，空列表为 false。 */
fn anyValue<T>(List<T> items,bool fn(T) predicate) -> bool ;
/** 从 initial 开始顺序累积。 */
fn foldValue<T>(List<T> items,T initial,T fn(T,T) folder) -> T ;
/** 对各元素调用 mapper，返回新列表；R 由回调结果类型推导。 */
fn mapValue<T>(List<T> items,R fn(T) mapper) -> List<R> ;
/** 返回满足 predicate 的元素列表副本。 */
fn filterValue<T>(List<T> items,bool fn(T) predicate) -> List<T> ;
/** 用首元素作初值累积；空列表报错。 */
fn reduceValue<T>(List<T> items,T fn(T,T) folder) -> T ;
/** 从显式 initial 累积，等价 foldValue。 */
fn reduceValue<T>(List<T> items,T initial,T fn(T,T) folder) -> T ;
/** 对数值列表求和。 */
fn sumValue<T>(List<T> items) -> T ;
/** 统计等于 value 的元素数量。 */
fn countValue<T>(List<T> items,T value) -> int64 ;
/** 统计满足 predicate 的元素数量。 */
fn countValue<T>(List<T> items,bool fn(T) predicate) -> int64 ;
'''),
}
