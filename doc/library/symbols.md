# 全部库函数符号

<!-- LANGUAGE NAVIGATION -->
[English（中文原文）](symbols.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

[返回库目录](README.md)

| 限定名 | 签名 |
| --- | --- |
| [std::algorithms::allValue](std-algorithms.md#api-18) | `fn allValue<T>(List<T> items,bool fn(T) predicate) -> bool` |
| [std::algorithms::anyValue](std-algorithms.md#api-19) | `fn anyValue<T>(List<T> items,bool fn(T) predicate) -> bool` |
| [std::algorithms::binarySearchReference](std-algorithms.md#api-7) | `fn binarySearchReference<T>(T &const data, int64 count, T value) -> int64` |
| [std::algorithms::binarySearchValue](std-algorithms.md#api-14) | `fn binarySearchValue<T>(List<T> items,T value) -> int64` |
| [std::algorithms::choiceValue](std-algorithms.md#api-0) | `fn choiceValue<T>(std::core::List<T> items, uint64 seed) -> T` |
| [std::algorithms::clampValue](std-algorithms.md#api-17) | `fn clampValue<T>(T value,T low,T high) -> T` |
| [std::algorithms::countReference](std-algorithms.md#api-10) | `fn countReference<T>(T &const data, int64 count, T value) -> int64` |
| [std::algorithms::countValue](std-algorithms.md#api-26) | `fn countValue<T>(List<T> items,T value) -> int64` |
| [std::algorithms::countValue](std-algorithms.md#api-27) | `fn countValue<T>(List<T> items,bool fn(T) predicate) -> int64` |
| [std::algorithms::filterValue](std-algorithms.md#api-22) | `fn filterValue<T>(List<T> items,bool fn(T) predicate) -> List<T>` |
| [std::algorithms::findReference](std-algorithms.md#api-6) | `fn findReference<T>(T &const data, int64 count, T value) -> int64` |
| [std::algorithms::findValue](std-algorithms.md#api-13) | `fn findValue<T>(List<T> items,T value) -> int64` |
| [std::algorithms::foldValue](std-algorithms.md#api-20) | `fn foldValue<T>(List<T> items,T initial,T fn(T,T) folder) -> T` |
| [std::algorithms::mapValue](std-algorithms.md#api-21) | `fn mapValue<T>(List<T> items,R fn(T) mapper) -> List<R>` |
| [std::algorithms::maxReference](std-algorithms.md#api-9) | `fn maxReference<T>(T &mut data, int64 count) -> Option<T &mut>` |
| [std::algorithms::maxValue](std-algorithms.md#api-16) | `fn maxValue<T>(T first,T rest...) -> T` |
| [std::algorithms::minReference](std-algorithms.md#api-8) | `fn minReference<T>(T &mut data, int64 count) -> Option<T &mut>` |
| [std::algorithms::minValue](std-algorithms.md#api-15) | `fn minValue<T>(T first,T rest...) -> T` |
| [std::algorithms::reduceValue](std-algorithms.md#api-23) | `fn reduceValue<T>(List<T> items,T fn(T,T) folder) -> T` |
| [std::algorithms::reduceValue](std-algorithms.md#api-24) | `fn reduceValue<T>(List<T> items,T initial,T fn(T,T) folder) -> T` |
| [std::algorithms::reverseReference](std-algorithms.md#api-5) | `fn reverseReference<T>(T &mut data, int64 count)` |
| [std::algorithms::shuffleReference](std-algorithms.md#api-2) | `fn shuffleReference<T>(T &mut data, int64 count, uint64 seed)` |
| [std::algorithms::shuffleValue](std-algorithms.md#api-1) | `fn shuffleValue<T>(std::core::List<T> items, uint64 seed) -> std::core::List<T>` |
| [std::algorithms::sortReference](std-algorithms.md#api-4) | `fn sortReference<T>(T &mut data, int64 count)` |
| [std::algorithms::sortValue](std-algorithms.md#api-12) | `fn sortValue<T>(List<T> items) -> List<T>` |
| [std::algorithms::sumReference](std-algorithms.md#api-11) | `fn sumReference<T>(T &mut data, int64 count) -> T` |
| [std::algorithms::sumValue](std-algorithms.md#api-25) | `fn sumValue<T>(List<T> items) -> T` |
| [std::algorithms::zipValue](std-algorithms.md#api-3) | `fn zipValue<T, U>(std::core::List<T> left, std::core::List<U> right) -> std::core::List<(T, U)>` |
| [std::audio::close](std-audio.md#api-6) | `fn close()` |
| [std::audio::isPlaying](std-audio.md#api-4) | `fn isPlaying(int64 id) -> bool` |
| [std::audio::load](std-audio.md#api-1) | `fn load(String path) -> int64` |
| [std::audio::open](std-audio.md#api-0) | `fn open() -> bool` |
| [std::audio::play](std-audio.md#api-2) | `fn play(int64 id) -> bool` |
| [std::audio::stop](std-audio.md#api-3) | `fn stop(int64 id) -> bool` |
| [std::audio::unload](std-audio.md#api-5) | `fn unload(int64 id) -> bool` |
| [std::core::Add::leftAdd](std-core.md#api-388) | `R leftAdd(T value)` |
| [std::core::And::leftBitAnd](std-core.md#api-410) | `R leftBitAnd(T value)` |
| [std::core::Any::clear](std-core.md#api-371) | `fn clear()` |
| [std::core::Any::copy](std-core.md#api-369) | `Any copy()` |
| [std::core::Any::getOptional](std-core.md#api-375) | `fn getOptional() -> Option<T &mut>` |
| [std::core::Any::getReference](std-core.md#api-374) | `fn getReference() -> T &mut` |
| [std::core::Any::getValue](std-core.md#api-373) | `fn getValue() -> T` |
| [std::core::Any::isEmpty](std-core.md#api-370) | `fn isEmpty() -> bool` |
| [std::core::Any::set](std-core.md#api-372) | `fn set(T value) -> int64` |
| [std::core::Arc::clone](std-core.md#api-272) | `fn clone() -> Arc<T>` |
| [std::core::Arc::close](std-core.md#api-275) | `fn close()` |
| [std::core::Arc::create](std-core.md#api-270) | `static fn create(T value) -> Arc<T>` |
| [std::core::Arc::downgrade](std-core.md#api-274) | `fn downgrade() -> Weak<T>` |
| [std::core::Arc::get](std-core.md#api-273) | `fn get() -> T` |
| [std::core::Arc::isEmpty](std-core.md#api-271) | `fn isEmpty() -> bool` |
| [std::core::Atomic::compareExchange](std-core.md#api-284) | `fn compareExchange(int64 expected, int64 desired) -> bool` |
| [std::core::Atomic::create](std-core.md#api-279) | `static fn create(T value) -> Atomic<T>` |
| [std::core::Atomic::fetchAdd](std-core.md#api-283) | `fn fetchAdd(int64 delta) -> int64` |
| [std::core::Atomic::id](std-core.md#api-285) | `fn id() -> int64` |
| [std::core::Atomic::load](std-core.md#api-280) | `fn load() -> T` |
| [std::core::Atomic::store](std-core.md#api-281) | `fn store(T value)` |
| [std::core::Atomic::swap](std-core.md#api-282) | `fn swap(T value) -> T` |
| [std::core::BarePtr::castTo](std-core.md#api-432) | `unsafe fn castTo<U>() -> BarePtr<U>` |
| [std::core::BarePtr::leftAdd](std-core.md#api-133) | `fn leftAdd(int64 elements) -> BarePtr<T>` |
| [std::core::BarePtr::leftSub](std-core.md#api-136) | `fn leftSub(BarePtr<T> other) -> int64` |
| [std::core::BarePtr::leftSub](std-core.md#api-135) | `fn leftSub(int64 elements) -> BarePtr<T>` |
| [std::core::BarePtr::rightAdd](std-core.md#api-134) | `fn rightAdd(int64 elements) -> BarePtr<T>` |
| [std::core::BitNot::bitNot](std-core.md#api-421) | `R bitNot(T value)` |
| [std::core::Box::close](std-core.md#api-158) | `fn close()` |
| [std::core::Box::get](std-core.md#api-156) | `fn get() -> T` |
| [std::core::Box::isEmpty](std-core.md#api-155) | `fn isEmpty() -> bool` |
| [std::core::Box::newBox](std-core.md#api-154) | `static fn newBox(T value) -> Box<T>` |
| [std::core::Box::take](std-core.md#api-157) | `fn take() -> T` |
| [std::core::Closeable::close](std-core.md#api-321) | `fn close()` |
| [std::core::Copy::copy](std-core.md#api-424) | `T copy()` |
| [std::core::Debug::debug](std-core.md#api-55) | `fn debug() -> String` |
| [std::core::Divide::leftDiv](std-core.md#api-394) | `R leftDiv(T value)` |
| [std::core::Drop::drop](std-core.md#api-320) | `fn drop()` |
| [std::core::Equal::leftEqual](std-core.md#api-398) | `R leftEqual(T value)` |
| [std::core::Error::toString](std-core.md#api-56) | `fn toString() -> String` |
| [std::core::ExplicitConvert::explicitConvert](std-core.md#api-425) | `fn explicitConvert() -> T` |
| [std::core::File::print](std-core.md#api-59) | `fn print(String text) -> int64` |
| [std::core::File::println](std-core.md#api-60) | `fn println(String text = "") -> int64` |
| [std::core::FromResidual::fromResidual](std-core.md#api-98) | `static fn fromResidual(R residual) -> F` |
| [std::core::Greater::leftGreater](std-core.md#api-406) | `R leftGreater(T value)` |
| [std::core::GreaterOrEqual::leftGreaterEqual](std-core.md#api-408) | `R leftGreaterEqual(T value)` |
| [std::core::Hash::hash](std-core.md#api-423) | `fn hash(T value) -> uint64` |
| [std::core::ImplicitConvert::implicitConvert](std-core.md#api-426) | `fn implicitConvert() -> T` |
| [std::core::Index::index](std-core.md#api-427) | `fn index(T key) -> R` |
| [std::core::Iter::all](std-core.md#api-168) | `fn all(bool fn(T) predicate) -> bool` |
| [std::core::Iter::any](std-core.md#api-169) | `fn any(bool fn(T) predicate) -> bool` |
| [std::core::Iter::count](std-core.md#api-165) | `fn count() -> int64` |
| [std::core::Iter::find](std-core.md#api-170) | `fn find(bool fn(T) predicate) -> Option<T>` |
| [std::core::Iter::forEach](std-core.md#api-171) | `fn forEach(void fn(T) action)` |
| [std::core::Iter::iterator](std-core.md#api-164) | `fn iterator(int64 index) -> Option<T>` |
| [std::core::Iter::last](std-core.md#api-167) | `fn last() -> Option<T>` |
| [std::core::Iter::next](std-core.md#api-162) | `fn next() -> Option<T>` |
| [std::core::Iter::nth](std-core.md#api-166) | `fn nth(int64 index) -> Option<T>` |
| [std::core::Iter::peek](std-core.md#api-161) | `fn peek() -> Option<T>` |
| [std::core::Iter::sizeHint](std-core.md#api-163) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterBufferState::next](std-core.md#api-236) | `fn next() -> Option<T>` |
| [std::core::IterBufferState::sizeHint](std-core.md#api-237) | `fn sizeHint() -> (int64,Option<int64>)` |
| [std::core::IterChainState::next](std-core.md#api-207) | `fn next() -> Option<T>` |
| [std::core::IterChainState::sizeHint](std-core.md#api-208) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterCharsState::next](std-core.md#api-262) | `fn next() -> Option<char>` |
| [std::core::IterCharsState::sizeHint](std-core.md#api-263) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterConstListState::next](std-core.md#api-249) | `fn next() -> Option<T &const>` |
| [std::core::IterConstListState::sizeHint](std-core.md#api-250) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterCycleState::next](std-core.md#api-225) | `fn next() -> Option<T>` |
| [std::core::IterCycleState::sizeHint](std-core.md#api-226) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterEnumerateState::next](std-core.md#api-213) | `fn next() -> Option<(int64,T)>` |
| [std::core::IterEnumerateState::sizeHint](std-core.md#api-214) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterFilterMapState::next](std-core.md#api-189) | `fn next() -> Option<U>` |
| [std::core::IterFilterMapState::sizeHint](std-core.md#api-190) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterFilterState::next](std-core.md#api-186) | `fn next() -> Option<T>` |
| [std::core::IterFilterState::sizeHint](std-core.md#api-187) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterFuseState::next](std-core.md#api-219) | `fn next() -> Option<T>` |
| [std::core::IterFuseState::sizeHint](std-core.md#api-220) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterInspectState::next](std-core.md#api-222) | `fn next() -> Option<T>` |
| [std::core::IterInspectState::sizeHint](std-core.md#api-223) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterListState::next](std-core.md#api-176) | `fn next() -> Option<T>` |
| [std::core::IterListState::sizeHint](std-core.md#api-177) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterMapState::next](std-core.md#api-183) | `fn next() -> Option<U>` |
| [std::core::IterMapState::sizeHint](std-core.md#api-184) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterMapWhileState::next](std-core.md#api-192) | `fn next() -> Option<U>` |
| [std::core::IterMapWhileState::sizeHint](std-core.md#api-193) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterMutListState::next](std-core.md#api-251) | `fn next() -> Option<T &mut>` |
| [std::core::IterMutListState::sizeHint](std-core.md#api-252) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterNext::next](std-core.md#api-159) | `fn next() -> Option<T>` |
| [std::core::IterNext::sizeHint](std-core.md#api-160) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterRangeState::next](std-core.md#api-179) | `fn next() -> Option<int64>` |
| [std::core::IterRangeState::sizeHint](std-core.md#api-180) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterRepeatState::next](std-core.md#api-265) | `fn next() -> Option<T>` |
| [std::core::IterRepeatState::sizeHint](std-core.md#api-266) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterScanState::next](std-core.md#api-228) | `fn next() -> Option<U>` |
| [std::core::IterScanState::sizeHint](std-core.md#api-229) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterSkipState::next](std-core.md#api-204) | `fn next() -> Option<T>` |
| [std::core::IterSkipState::sizeHint](std-core.md#api-205) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterSkipWhileState::next](std-core.md#api-198) | `fn next() -> Option<T>` |
| [std::core::IterSkipWhileState::sizeHint](std-core.md#api-199) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterSpanState::next](std-core.md#api-259) | `fn next() -> Option<T &const>` |
| [std::core::IterSpanState::sizeHint](std-core.md#api-260) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterStepState::next](std-core.md#api-216) | `fn next() -> Option<T>` |
| [std::core::IterStepState::sizeHint](std-core.md#api-217) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterTakeState::next](std-core.md#api-201) | `fn next() -> Option<T>` |
| [std::core::IterTakeState::sizeHint](std-core.md#api-202) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterTakeWhileState::next](std-core.md#api-195) | `fn next() -> Option<T>` |
| [std::core::IterTakeWhileState::sizeHint](std-core.md#api-196) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::IterZipState::next](std-core.md#api-210) | `fn next() -> Option<(T,U)>` |
| [std::core::IterZipState::sizeHint](std-core.md#api-211) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::Iterator::iterator](std-core.md#api-428) | `fn iterator(int64 index) -> Option<R>` |
| [std::core::IteratorValueState::next](std-core.md#api-173) | `fn next() -> Option<T>` |
| [std::core::IteratorValueState::sizeHint](std-core.md#api-174) | `fn sizeHint() -> (int64, Option<int64>)` |
| [std::core::Less::leftLess](std-core.md#api-402) | `R leftLess(T value)` |
| [std::core::LessOrEqual::leftLessEqual](std-core.md#api-404) | `R leftLessEqual(T value)` |
| [std::core::List::at](std-core.md#api-344) | `fn at(int64 index) -> T` |
| [std::core::List::clear](std-core.md#api-350) | `fn clear() -> int64` |
| [std::core::List::contains](std-core.md#api-348) | `fn contains(T value) -> bool` |
| [std::core::List::copy](std-core.md#api-341) | `List<T> copy()` |
| [std::core::List::has](std-core.md#api-349) | `fn has(T value) -> bool` |
| [std::core::List::indexOf](std-core.md#api-347) | `fn indexOf(T value) -> int64` |
| [std::core::List::insert](std-core.md#api-343) | `fn insert(int64 index, T value) -> int64` |
| [std::core::List::len](std-core.md#api-351) | `fn len() -> int64` |
| [std::core::List::pop](std-core.md#api-345) | `fn pop() -> T` |
| [std::core::List::push](std-core.md#api-342) | `fn push(T value) -> int64` |
| [std::core::List::remove](std-core.md#api-346) | `fn remove(int64 index) -> int64` |
| [std::core::Map::clear](std-core.md#api-367) | `fn clear() -> int64` |
| [std::core::Map::contains](std-core.md#api-363) | `fn contains(K key) -> int64` |
| [std::core::Map::copy](std-core.md#api-360) | `Map<K,V> copy()` |
| [std::core::Map::has](std-core.md#api-362) | `fn has(K key) -> int64` |
| [std::core::Map::keyAt](std-core.md#api-365) | `fn keyAt(int64 index) -> K` |
| [std::core::Map::len](std-core.md#api-368) | `fn len() -> int64` |
| [std::core::Map::put](std-core.md#api-361) | `fn put(K key,V value) -> int64` |
| [std::core::Map::remove](std-core.md#api-364) | `fn remove(K key) -> int64` |
| [std::core::Map::valAt](std-core.md#api-366) | `fn valAt(int64 index) -> V` |
| [std::core::MessageError::from](std-core.md#api-58) | `static fn from(String text) -> MessageError` |
| [std::core::MessageError::toString](std-core.md#api-57) | `fn toString() -> String` |
| [std::core::Modulo::leftMod](std-core.md#api-396) | `R leftMod(T value)` |
| [std::core::Multiply::leftMul](std-core.md#api-392) | `R leftMul(T value)` |
| [std::core::Mutex::create](std-core.md#api-296) | `static fn create(T value) -> Mutex<T>` |
| [std::core::Mutex::lock](std-core.md#api-297) | `fn lock() -> WriteGuard<T>` |
| [std::core::Mutex::withLock](std-core.md#api-298) | `fn withLock<R>(R fn(T &mut) action) -> R` |
| [std::core::Negate::negate](std-core.md#api-420) | `R negate(T value)` |
| [std::core::NextValue::nextValue](std-core.md#api-124) | `fn nextValue(T end, bool inclusive) -> Option<T>` |
| [std::core::NotEqual::leftNotEqual](std-core.md#api-400) | `R leftNotEqual(T value)` |
| [std::core::Option::andThen](std-core.md#api-109) | `fn andThen(Option<T> fn(T) mapper) -> Option<T>` |
| [std::core::Option::branch](std-core.md#api-99) | `fn branch() -> TryBranch<T, NoneResidual>` |
| [std::core::Option::expect](std-core.md#api-107) | `fn expect(String message) -> T` |
| [std::core::Option::fromResidual](std-core.md#api-101) | `static fn fromResidual(NoneResidual residual) -> Option<T>` |
| [std::core::Option::intoBranch](std-core.md#api-100) | `fn intoBranch() -> TryBranch<T, NoneResidual>` |
| [std::core::Option::isNone](std-core.md#api-103) | `fn isNone() -> bool` |
| [std::core::Option::isValue](std-core.md#api-102) | `fn isValue() -> bool` |
| [std::core::Option::okOr](std-core.md#api-430) | `fn okOr<E>(E error) -> Result<T,E>` |
| [std::core::Option::okOrElse](std-core.md#api-431) | `fn okOrElse<E>(E fn() factory) -> Result<T,E>` |
| [std::core::Option::take](std-core.md#api-104) | `fn take() -> T` |
| [std::core::Option::transform](std-core.md#api-108) | `fn transform(T fn(T) mapper) -> Option<T>` |
| [std::core::Option::unwrap](std-core.md#api-105) | `fn unwrap() -> T` |
| [std::core::Option::unwrapOr](std-core.md#api-106) | `fn unwrapOr(T fallback) -> T` |
| [std::core::Or::leftBitOr](std-core.md#api-412) | `R leftBitOr(T value)` |
| [std::core::Pair::create](std-core.md#api-126) | `static fn create((K, V) value) -> Pair<K, V>` |
| [std::core::Pair::create](std-core.md#api-125) | `static fn create(K first, V second) -> Pair<K, V>` |
| [std::core::Pair::toTuple](std-core.md#api-127) | `fn toTuple() -> (K, V)` |
| [std::core::Positive::positive](std-core.md#api-422) | `R positive(T value)` |
| [std::core::RawStorage::allocate](std-core.md#api-149) | `static fn allocate(int64 capacity) -> RawStorage<T>` |
| [std::core::RawStorage::capacity](std-core.md#api-150) | `fn capacity() -> int64` |
| [std::core::RawStorage::close](std-core.md#api-153) | `fn close()` |
| [std::core::RawStorage::isInitialized](std-core.md#api-152) | `fn isInitialized(int64 index) -> bool` |
| [std::core::RawStorage::pointer](std-core.md#api-151) | `fn pointer(int64 index) -> RawPtr<T>` |
| [std::core::ReadGuard::drop](std-core.md#api-287) | `fn drop()` |
| [std::core::ReadGuard::get](std-core.md#api-286) | `fn get() -> T` |
| [std::core::Receive::isReady](std-core.md#api-299) | `fn isReady() -> bool` |
| [std::core::Receiver::close](std-core.md#api-307) | `fn close()` |
| [std::core::Receiver::receive](std-core.md#api-305) | `fn receive() -> Receive<T>` |
| [std::core::Receiver::receiveFor](std-core.md#api-304) | `fn receiveFor(int64 millis) -> Receive<T>` |
| [std::core::Receiver::tryReceive](std-core.md#api-306) | `fn tryReceive() -> Receive<T>` |
| [std::core::Result::andThen](std-core.md#api-123) | `fn andThen(Result<T, E> fn(T) mapper) -> Result<T, E>` |
| [std::core::Result::branch](std-core.md#api-110) | `fn branch() -> TryBranch<T, ErrorResidual<E>>` |
| [std::core::Result::error](std-core.md#api-121) | `fn error() -> E` |
| [std::core::Result::expect](std-core.md#api-119) | `fn expect(String message) -> T` |
| [std::core::Result::fromResidual](std-core.md#api-112) | `static fn fromResidual(ErrorResidual<E> residual) -> Result<T,E>` |
| [std::core::Result::intoBranch](std-core.md#api-111) | `fn intoBranch() -> TryBranch<T, ErrorResidual<E>>` |
| [std::core::Result::isErr](std-core.md#api-115) | `fn isErr() -> bool` |
| [std::core::Result::isOk](std-core.md#api-114) | `fn isOk() -> bool` |
| [std::core::Result::mapErr](std-core.md#api-429) | `fn mapErr<F>(F fn(E) mapper) -> Result<T,F>` |
| [std::core::Result::ok](std-core.md#api-113) | `fn ok() -> Option<T>` |
| [std::core::Result::take](std-core.md#api-116) | `fn take() -> T` |
| [std::core::Result::takeError](std-core.md#api-120) | `fn takeError() -> E` |
| [std::core::Result::transform](std-core.md#api-122) | `fn transform(T fn(T) mapper) -> Result<T, E>` |
| [std::core::Result::unwrap](std-core.md#api-117) | `fn unwrap() -> T` |
| [std::core::Result::unwrapOr](std-core.md#api-118) | `fn unwrapOr(T fallback) -> T` |
| [std::core::RightAdd::rightAdd](std-core.md#api-389) | `R rightAdd(T value)` |
| [std::core::RightAnd::rightBitAnd](std-core.md#api-411) | `R rightBitAnd(T value)` |
| [std::core::RightDivide::rightDiv](std-core.md#api-395) | `R rightDiv(T value)` |
| [std::core::RightEqual::rightEqual](std-core.md#api-399) | `R rightEqual(T value)` |
| [std::core::RightGreater::rightGreater](std-core.md#api-407) | `R rightGreater(T value)` |
| [std::core::RightGreaterOrEqual::rightGreaterEqual](std-core.md#api-409) | `R rightGreaterEqual(T value)` |
| [std::core::RightLess::rightLess](std-core.md#api-403) | `R rightLess(T value)` |
| [std::core::RightLessOrEqual::rightLessEqual](std-core.md#api-405) | `R rightLessEqual(T value)` |
| [std::core::RightModulo::rightMod](std-core.md#api-397) | `R rightMod(T value)` |
| [std::core::RightMultiply::rightMul](std-core.md#api-393) | `R rightMul(T value)` |
| [std::core::RightNotEqual::rightNotEqual](std-core.md#api-401) | `R rightNotEqual(T value)` |
| [std::core::RightOr::rightBitOr](std-core.md#api-413) | `R rightBitOr(T value)` |
| [std::core::RightShiftLeft::rightShiftLeft](std-core.md#api-417) | `R rightShiftLeft(T value)` |
| [std::core::RightShiftRight::rightShiftRight](std-core.md#api-419) | `R rightShiftRight(T value)` |
| [std::core::RightSubtract::rightSub](std-core.md#api-391) | `R rightSub(T value)` |
| [std::core::RightXor::rightBitXor](std-core.md#api-415) | `R rightBitXor(T value)` |
| [std::core::RwLock::create](std-core.md#api-291) | `static fn create(T value) -> RwLock<T>` |
| [std::core::RwLock::read](std-core.md#api-292) | `fn read() -> ReadGuard<T>` |
| [std::core::RwLock::withRead](std-core.md#api-294) | `fn withRead<R>(R fn(T &const) action) -> R` |
| [std::core::RwLock::withWrite](std-core.md#api-295) | `fn withWrite<R>(R fn(T &mut) action) -> R` |
| [std::core::RwLock::write](std-core.md#api-293) | `fn write() -> WriteGuard<T>` |
| [std::core::Sender::close](std-core.md#api-303) | `fn close()` |
| [std::core::Sender::send](std-core.md#api-300) | `fn send(T value) -> int64` |
| [std::core::Sender::sendFor](std-core.md#api-302) | `fn sendFor(T value, int64 millis) -> int64` |
| [std::core::Sender::trySend](std-core.md#api-301) | `fn trySend(T value) -> int64` |
| [std::core::Set::add](std-core.md#api-353) | `fn add(T value) -> int64` |
| [std::core::Set::at](std-core.md#api-357) | `fn at(int64 index) -> T` |
| [std::core::Set::clear](std-core.md#api-358) | `fn clear() -> int64` |
| [std::core::Set::contains](std-core.md#api-355) | `fn contains(T value) -> int64` |
| [std::core::Set::copy](std-core.md#api-352) | `Set<T> copy()` |
| [std::core::Set::has](std-core.md#api-354) | `fn has(T value) -> int64` |
| [std::core::Set::len](std-core.md#api-359) | `fn len() -> int64` |
| [std::core::Set::remove](std-core.md#api-356) | `fn remove(T value) -> int64` |
| [std::core::ShiftLeft::leftShiftLeft](std-core.md#api-416) | `R leftShiftLeft(T value)` |
| [std::core::ShiftRight::leftShiftRight](std-core.md#api-418) | `R leftShiftRight(T value)` |
| [std::core::String::append](std-core.md#api-7) | `fn append(String text)` |
| [std::core::String::byteAt](std-core.md#api-24) | `fn byteAt(int64 index) -> Option<uint8>` |
| [std::core::String::byteLength](std-core.md#api-3) | `fn byteLength() -> int64` |
| [std::core::String::bytes](std-core.md#api-51) | `fn bytes() -> List<uint8>` |
| [std::core::String::capacity](std-core.md#api-4) | `fn capacity() -> int64` |
| [std::core::String::charAt](std-core.md#api-46) | `fn charAt(int64 index) -> Option<String>` |
| [std::core::String::charLength](std-core.md#api-16) | `fn charLength() -> int64` |
| [std::core::String::clear](std-core.md#api-8) | `fn clear()` |
| [std::core::String::compare](std-core.md#api-23) | `fn compare(String text) -> int64` |
| [std::core::String::concat](std-core.md#api-53) | `fn concat(String text) -> String` |
| [std::core::String::contains](std-core.md#api-19) | `fn contains(String text) -> bool` |
| [std::core::String::count](std-core.md#api-22) | `fn count(String text) -> int64` |
| [std::core::String::endsWith](std-core.md#api-21) | `fn endsWith(String text) -> bool` |
| [std::core::String::indexOf](std-core.md#api-17) | `fn indexOf(String text, int64 start = 0) -> int64` |
| [std::core::String::insert](std-core.md#api-43) | `fn insert(int64 index, String text) -> String` |
| [std::core::String::isAlnum](std-core.md#api-14) | `fn isAlnum() -> bool` |
| [std::core::String::isAlpha](std-core.md#api-13) | `fn isAlpha() -> bool` |
| [std::core::String::isAscii](std-core.md#api-15) | `fn isAscii() -> bool` |
| [std::core::String::isBlank](std-core.md#api-11) | `fn isBlank() -> bool` |
| [std::core::String::isDigit](std-core.md#api-12) | `fn isDigit() -> bool` |
| [std::core::String::isEmpty](std-core.md#api-10) | `fn isEmpty() -> bool` |
| [std::core::String::join](std-core.md#api-52) | `fn join(List<String> items) -> String` |
| [std::core::String::lastIndexOf](std-core.md#api-18) | `fn lastIndexOf(String text, int64 start = 0 - 1) -> int64` |
| [std::core::String::left](std-core.md#api-27) | `fn left(int64 count) -> String` |
| [std::core::String::length](std-core.md#api-1) | `fn length() -> int64` |
| [std::core::String::lines](std-core.md#api-49) | `fn lines(bool keepEmpty = true) -> List<String>` |
| [std::core::String::maxCapacity](std-core.md#api-5) | `fn maxCapacity() -> int64` |
| [std::core::String::padEnd](std-core.md#api-40) | `fn padEnd(int64 length, String fill = " ") -> String` |
| [std::core::String::padStart](std-core.md#api-39) | `fn padStart(int64 length, String fill = " ") -> String` |
| [std::core::String::prepend](std-core.md#api-54) | `fn prepend(String text) -> String` |
| [std::core::String::remove](std-core.md#api-44) | `fn remove(int64 start, int64 count = 0 - 1) -> String` |
| [std::core::String::removePrefix](std-core.md#api-41) | `fn removePrefix(String prefix) -> String` |
| [std::core::String::removeSuffix](std-core.md#api-42) | `fn removeSuffix(String suffix) -> String` |
| [std::core::String::repeat](std-core.md#api-37) | `fn repeat(int64 count) -> String` |
| [std::core::String::replace](std-core.md#api-36) | `fn replace(String before, String after) -> String` |
| [std::core::String::replaceAll](std-core.md#api-35) | `fn replaceAll(String before, String after) -> String` |
| [std::core::String::replaceFirst](std-core.md#api-34) | `fn replaceFirst(String before, String after) -> String` |
| [std::core::String::reserve](std-core.md#api-6) | `fn reserve(int64 bytes)` |
| [std::core::String::reverse](std-core.md#api-38) | `fn reverse() -> String` |
| [std::core::String::right](std-core.md#api-28) | `fn right(int64 count) -> String` |
| [std::core::String::size](std-core.md#api-2) | `fn size() -> int64` |
| [std::core::String::slice](std-core.md#api-26) | `fn slice(int64 start, int64 end) -> String` |
| [std::core::String::split](std-core.md#api-47) | `fn split(String separator, bool keepEmpty = true) -> List<String>` |
| [std::core::String::splitWhitespace](std-core.md#api-48) | `fn splitWhitespace() -> List<String>` |
| [std::core::String::startsWith](std-core.md#api-20) | `fn startsWith(String text) -> bool` |
| [std::core::String::substring](std-core.md#api-25) | `fn substring(int64 start, int64 count = 0 - 1) -> String` |
| [std::core::String::toLower](std-core.md#api-32) | `fn toLower() -> String` |
| [std::core::String::toUpper](std-core.md#api-33) | `fn toUpper() -> String` |
| [std::core::String::trim](std-core.md#api-29) | `fn trim() -> String` |
| [std::core::String::trimEnd](std-core.md#api-31) | `fn trimEnd() -> String` |
| [std::core::String::trimStart](std-core.md#api-30) | `fn trimStart() -> String` |
| [std::core::String::truncate](std-core.md#api-9) | `fn truncate(int64 bytes)` |
| [std::core::String::unicodeChars](std-core.md#api-50) | `fn unicodeChars() -> List<String>` |
| [std::core::String::utf8Substring](std-core.md#api-45) | `fn utf8Substring(int64 start, int64 count = 0 - 1) -> String` |
| [std::core::Subtract::leftSub](std-core.md#api-390) | `R leftSub(T value)` |
| [std::core::Task::cancel](std-core.md#api-310) | `fn cancel()` |
| [std::core::Task::detach](std-core.md#api-312) | `fn detach()` |
| [std::core::Task::isFinished](std-core.md#api-311) | `fn isFinished() -> bool` |
| [std::core::Task::join](std-core.md#api-309) | `fn join() -> T` |
| [std::core::Try::branch](std-core.md#api-96) | `fn branch() -> TryBranch<T, R>` |
| [std::core::TryMove::intoBranch](std-core.md#api-97) | `fn intoBranch() -> TryBranch<T, R>` |
| [std::core::Weak::close](std-core.md#api-278) | `fn close()` |
| [std::core::Weak::isExpired](std-core.md#api-276) | `fn isExpired() -> bool` |
| [std::core::Weak::upgrade](std-core.md#api-277) | `fn upgrade() -> Arc<T>` |
| [std::core::WriteGuard::drop](std-core.md#api-290) | `fn drop()` |
| [std::core::WriteGuard::get](std-core.md#api-288) | `fn get() -> T` |
| [std::core::WriteGuard::set](std-core.md#api-289) | `fn set(T value)` |
| [std::core::Xor::leftBitXor](std-core.md#api-414) | `R leftBitXor(T value)` |
| [std::core::add](std-core.md#api-382) | `fn add(T left,U right) -> R` |
| [std::core::all](std-core.md#api-243) | `fn all<T>(Iter<T> &mut source, bool fn(T) predicate) -> bool` |
| [std::core::any](std-core.md#api-244) | `fn any<T>(Iter<T> &mut source, bool fn(T) predicate) -> bool` |
| [std::core::assert](std-core.md#api-92) | `fn assert(bool condition)` |
| [std::core::assert](std-core.md#api-93) | `fn assert(bool condition, String message)` |
| [std::core::assert](std-core.md#api-95) | `fn assert(bool condition, String message, int64 line)` |
| [std::core::assert](std-core.md#api-94) | `fn assert(bool condition, int64 line)` |
| [std::core::barePointer](std-core.md#api-137) | `unsafe fn barePointer<T>(RawPtr<T> pointer) -> BarePtr<T>` |
| [std::core::borrowAt](std-core.md#api-144) | `unsafe fn borrowAt<T>(RawPtr<T> pointer) -> T &mut` |
| [std::core::bytesToFloat32](std-core.md#api-71) | `fn bytesToFloat32(List<uint8> bytes) -> Option<float32>` |
| [std::core::bytesToFloat32](std-core.md#api-70) | `fn bytesToFloat32(List<uint8> bytes, bool bigEndian) -> Option<float32>` |
| [std::core::bytesToFloat32](std-core.md#api-73) | `fn bytesToFloat32(uint8 &const bytes, int64 count) -> Option<float32>` |
| [std::core::bytesToFloat32](std-core.md#api-72) | `fn bytesToFloat32(uint8 &const bytes, int64 count, bool bigEndian) -> Option<float32>` |
| [std::core::bytesToFloat32](std-core.md#api-75) | `fn bytesToFloat32(uint8 bytes[]) -> Option<float32>` |
| [std::core::bytesToFloat32](std-core.md#api-74) | `fn bytesToFloat32(uint8 bytes[], bool bigEndian) -> Option<float32>` |
| [std::core::bytesToFloat64](std-core.md#api-83) | `fn bytesToFloat64(List<uint8> bytes) -> Option<float64>` |
| [std::core::bytesToFloat64](std-core.md#api-82) | `fn bytesToFloat64(List<uint8> bytes, bool bigEndian) -> Option<float64>` |
| [std::core::bytesToFloat64](std-core.md#api-85) | `fn bytesToFloat64(uint8 &const bytes, int64 count) -> Option<float64>` |
| [std::core::bytesToFloat64](std-core.md#api-84) | `fn bytesToFloat64(uint8 &const bytes, int64 count, bool bigEndian) -> Option<float64>` |
| [std::core::bytesToFloat64](std-core.md#api-87) | `fn bytesToFloat64(uint8 bytes[]) -> Option<float64>` |
| [std::core::bytesToFloat64](std-core.md#api-86) | `fn bytesToFloat64(uint8 bytes[], bool bigEndian) -> Option<float64>` |
| [std::core::chain](std-core.md#api-209) | `fn chain<T>(Iter<T> left, Iter<T> right) -> Iter<T>` |
| [std::core::channel](std-core.md#api-308) | `fn channel<T>(int64 capacity) -> (Sender<T>, Receiver<T>)` |
| [std::core::chars](std-core.md#api-264) | `fn chars(String source) -> Iter<char>` |
| [std::core::chunk](std-core.md#api-269) | `fn chunk<T>(Iter<T> source, int64 length) -> Iter<List<T>>` |
| [std::core::collect](std-core.md#api-231) | `fn collect<T>(Iter<T> source) -> List<T>` |
| [std::core::countIter](std-core.md#api-240) | `fn countIter<T>(Iter<T> &mut source) -> int64` |
| [std::core::cycle](std-core.md#api-227) | `fn cycle<T>(Iter<T> source) -> Iter<T>` |
| [std::core::dereference](std-core.md#api-139) | `unsafe fn dereference<T>(BarePtr<T> pointer) -> T &mut` |
| [std::core::div](std-core.md#api-385) | `fn div(T left,U right) -> R` |
| [std::core::dropAt](std-core.md#api-147) | `unsafe fn dropAt<T>(RawPtr<T> pointer)` |
| [std::core::enumerate](std-core.md#api-215) | `fn enumerate<T>(Iter<T> source) -> Iter<(int64,T)>` |
| [std::core::eprint](std-core.md#api-324) | `fn eprint(String format, Any args...) -> int64` |
| [std::core::eprintln](std-core.md#api-325) | `fn eprintln(String format, Any args...) -> int64` |
| [std::core::eq](std-core.md#api-376) | `fn eq(T left,T right) -> bool` |
| [std::core::filter](std-core.md#api-188) | `fn filter<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>` |
| [std::core::filterMap](std-core.md#api-191) | `fn filterMap<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Iter<U>` |
| [std::core::find](std-core.md#api-245) | `fn find<T>(Iter<T> &mut source, bool fn(T) predicate) -> Option<T>` |
| [std::core::findMap](std-core.md#api-234) | `fn findMap<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Option<U>` |
| [std::core::float32ToBytes](std-core.md#api-69) | `fn float32ToBytes(float32 value) -> List<uint8>` |
| [std::core::float32ToBytes](std-core.md#api-68) | `fn float32ToBytes(float32 value, bool bigEndian) -> List<uint8>` |
| [std::core::float32ToBytes](std-core.md#api-77) | `fn float32ToBytes(float32 value, uint8 &mut bytes, int64 count) -> bool` |
| [std::core::float32ToBytes](std-core.md#api-76) | `fn float32ToBytes(float32 value, uint8 &mut bytes, int64 count, bool bigEndian) -> bool` |
| [std::core::float32ToBytes](std-core.md#api-79) | `fn float32ToBytes(float32 value, uint8[] &mut bytes) -> bool` |
| [std::core::float32ToBytes](std-core.md#api-78) | `fn float32ToBytes(float32 value, uint8[] &mut bytes, bool bigEndian) -> bool` |
| [std::core::float64ToBytes](std-core.md#api-81) | `fn float64ToBytes(float64 value) -> List<uint8>` |
| [std::core::float64ToBytes](std-core.md#api-80) | `fn float64ToBytes(float64 value, bool bigEndian) -> List<uint8>` |
| [std::core::float64ToBytes](std-core.md#api-89) | `fn float64ToBytes(float64 value, uint8 &mut bytes, int64 count) -> bool` |
| [std::core::float64ToBytes](std-core.md#api-88) | `fn float64ToBytes(float64 value, uint8 &mut bytes, int64 count, bool bigEndian) -> bool` |
| [std::core::float64ToBytes](std-core.md#api-91) | `fn float64ToBytes(float64 value, uint8[] &mut bytes) -> bool` |
| [std::core::float64ToBytes](std-core.md#api-90) | `fn float64ToBytes(float64 value, uint8[] &mut bytes, bool bigEndian) -> bool` |
| [std::core::fold](std-core.md#api-232) | `fn fold<T,A>(Iter<T> source, A initial, A fn(A, T) callback) -> A` |
| [std::core::forEach](std-core.md#api-246) | `fn forEach<T>(Iter<T> &mut source, void fn(T) action)` |
| [std::core::format](std-core.md#api-326) | `fn format(String format, Any args...) -> String` |
| [std::core::fromIterator](std-core.md#api-175) | `fn fromIterator<T,S : Iterator<T>>(S source) -> Iter<T>` |
| [std::core::fromList](std-core.md#api-178) | `fn fromList<T>(List<T> values) -> Iter<T>` |
| [std::core::fromRange](std-core.md#api-248) | `fn fromRange(std::core::__Range source) -> Iter<int64>` |
| [std::core::fromSpan](std-core.md#api-261) | `fn fromSpan<T>(T &const source, int64 length) -> Iter<T &const>` |
| [std::core::fromState](std-core.md#api-172) | `fn fromState<T,S>(S state) -> Iter<T>` |
| [std::core::fuse](std-core.md#api-221) | `fn fuse<T>(Iter<T> source) -> Iter<T>` |
| [std::core::ge](std-core.md#api-381) | `fn ge(T left,T right) -> bool` |
| [std::core::groupBy](std-core.md#api-268) | `fn groupBy<T,K>(Iter<T> source, K fn(T) key_of) -> Map<K,List<T>>` |
| [std::core::gt](std-core.md#api-380) | `fn gt(T left,T right) -> bool` |
| [std::core::index](std-core.md#api-387) | `fn index(T &const data,int64 index) -> T` |
| [std::core::initAt](std-core.md#api-142) | `unsafe fn initAt<T>(RawPtr<T> pointer, T value)` |
| [std::core::inputBool](std-core.md#api-333) | `fn inputBool() -> bool` |
| [std::core::inputChar](std-core.md#api-334) | `fn inputChar() -> char` |
| [std::core::inputFloat](std-core.md#api-332) | `fn inputFloat() -> float64` |
| [std::core::inputInt](std-core.md#api-330) | `fn inputInt() -> int64` |
| [std::core::inputLine](std-core.md#api-329) | `fn inputLine() -> String` |
| [std::core::inputUInt](std-core.md#api-331) | `fn inputUInt() -> uint64` |
| [std::core::inspect](std-core.md#api-224) | `fn inspect<T>(Iter<T> source, void fn(T) action) -> Iter<T>` |
| [std::core::intIter](std-core.md#api-182) | `fn intIter(int64 start, int64 stop) -> Iter<int64>` |
| [std::core::intIter](std-core.md#api-181) | `fn intIter(int64 start, int64 stop, int64 step) -> Iter<int64>` |
| [std::core::isType](std-core.md#api-128) | `fn isType<T>(Any &const value) -> bool` |
| [std::core::last](std-core.md#api-242) | `fn last<T>(Iter<T> &mut source) -> Option<T>` |
| [std::core::le](std-core.md#api-379) | `fn le(T left,T right) -> bool` |
| [std::core::len](std-core.md#api-336) | `fn len(Any value) -> int64` |
| [std::core::listIntoIter](std-core.md#api-247) | `fn listIntoIter<T>(List<T> &mut source) -> Iter<T>` |
| [std::core::listIter](std-core.md#api-253) | `fn listIter<T>(List<T> &const source) -> Iter<T &const>` |
| [std::core::listIterMut](std-core.md#api-254) | `fn listIterMut<T>(List<T> &mut source) -> Iter<T &mut>` |
| [std::core::lt](std-core.md#api-378) | `fn lt(T left,T right) -> bool` |
| [std::core::map](std-core.md#api-185) | `fn map<T,U>(Iter<T> source, U fn(T) callback) -> Iter<U>` |
| [std::core::mapIntoIter](std-core.md#api-257) | `fn mapIntoIter<K,V>(Map<K,V> &mut source) -> Iter<Pair<K,V>>` |
| [std::core::mapIter](std-core.md#api-258) | `fn mapIter<K,V>(Map<K,V> &const source) -> Iter<Pair<K,V>>` |
| [std::core::mapWhile](std-core.md#api-194) | `fn mapWhile<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Iter<U>` |
| [std::core::memcpy](std-core.md#api-339) | `fn memcpy(char &mut destination, char &const source, int64 bytes) -> int64` |
| [std::core::memcpy](std-core.md#api-140) | `unsafe fn memcpy<T,U>(BarePtr<T> destination, BarePtr<U> source, int64 bytes)` |
| [std::core::memset](std-core.md#api-340) | `fn memset(char &mut destination, int64 value, int64 bytes) -> int64` |
| [std::core::memset](std-core.md#api-141) | `unsafe fn memset<T>(BarePtr<T> destination, uint8 value, int64 bytes)` |
| [std::core::mod](std-core.md#api-386) | `fn mod(T left,U right) -> R` |
| [std::core::mul](std-core.md#api-384) | `fn mul(T left,U right) -> R` |
| [std::core::ne](std-core.md#api-377) | `fn ne(T left,T right) -> bool` |
| [std::core::nth](std-core.md#api-241) | `fn nth<T>(Iter<T> &mut source, int64 index) -> Option<T>` |
| [std::core::panic](std-core.md#api-335) | `fn panic(String message) -> int64` |
| [std::core::pause](std-core.md#api-328) | `fn pause() -> int64` |
| [std::core::peekingTakeWhile](std-core.md#api-239) | `fn peekingTakeWhile<T>(Iter<T> source, bool fn(T) predicate) -> (Iter<T>,Iter<T>)` |
| [std::core::pointerFromAddress](std-core.md#api-138) | `unsafe fn pointerFromAddress<T>(int64 address) -> BarePtr<T>` |
| [std::core::print](std-core.md#api-322) | `fn print(String format, Any args...) -> int64` |
| [std::core::println](std-core.md#api-323) | `fn println(String format, Any args...) -> int64` |
| [std::core::putChar](std-core.md#api-327) | `fn putChar(char value) -> int64` |
| [std::core::range](std-core.md#api-317) | `fn range(int64 start, int64 stop) -> __Range` |
| [std::core::range](std-core.md#api-318) | `fn range(int64 start, int64 stop, int64 step) -> __Range` |
| [std::core::rangeEq](std-core.md#api-319) | `fn rangeEq(int64 start, int64 stop) -> __Interval_int64` |
| [std::core::rawSize](std-core.md#api-0) | `fn rawSize<T>() -> int64` |
| [std::core::readAt](std-core.md#api-143) | `unsafe fn readAt<T>(RawPtr<T> pointer) -> T` |
| [std::core::readLine](std-core.md#api-61) | `fn readLine() -> String` |
| [std::core::readLines](std-core.md#api-62) | `fn readLines(int32 N) -> String` |
| [std::core::readLines](std-core.md#api-63) | `fn readLines(int64 N) -> String` |
| [std::core::relocateNonOverlapping](std-core.md#api-148) | `unsafe fn relocateNonOverlapping<T>(RawPtr<T> destination, RawPtr<T> source, int64 count)` |
| [std::core::repeat](std-core.md#api-267) | `fn repeat<T>(T value) -> Iter<T>` |
| [std::core::rev](std-core.md#api-238) | `fn rev<T>(Iter<T> source) -> Iter<T>` |
| [std::core::sameItems](std-core.md#api-235) | `fn sameItems<T>(Iter<T> left, Iter<T> right) -> bool` |
| [std::core::scan](std-core.md#api-230) | `fn scan<T,A,U>(Iter<T> source, A initial, Option<U> fn(A &mut, T) callback) -> Iter<U>` |
| [std::core::setIntoIter](std-core.md#api-255) | `fn setIntoIter<T>(Set<T> &mut source) -> Iter<T>` |
| [std::core::setIter](std-core.md#api-256) | `fn setIter<T>(Set<T> &const source) -> Iter<T>` |
| [std::core::skip](std-core.md#api-206) | `fn skip<T>(Iter<T> source, int64 amount) -> Iter<T>` |
| [std::core::skipWhile](std-core.md#api-200) | `fn skipWhile<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>` |
| [std::core::sleepFor](std-core.md#api-315) | `fn sleepFor(int64 millis) -> int64` |
| [std::core::spawn](std-core.md#api-313) | `fn spawn<T>(T fn() work) -> Task<T>` |
| [std::core::spawnWith](std-core.md#api-316) | `fn spawnWith<T,A>(A argument, T fn(A) work) -> Task<T>` |
| [std::core::stepBy](std-core.md#api-218) | `fn stepBy<T>(Iter<T> source, int64 step) -> Iter<T>` |
| [std::core::stopRequested](std-core.md#api-314) | `fn stopRequested() -> bool` |
| [std::core::stringBytes](std-core.md#api-132) | `fn stringBytes(String text) -> List<uint8>` |
| [std::core::sub](std-core.md#api-383) | `fn sub(T left,U right) -> R` |
| [std::core::take](std-core.md#api-203) | `fn take<T>(Iter<T> source, int64 amount) -> Iter<T>` |
| [std::core::takeAt](std-core.md#api-146) | `unsafe fn takeAt<T>(RawPtr<T> pointer) -> T` |
| [std::core::takeWhile](std-core.md#api-197) | `fn takeWhile<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>` |
| [std::core::toInt32](std-core.md#api-65) | `fn toInt32(float32 value) -> Option<int32>` |
| [std::core::toInt32](std-core.md#api-64) | `fn toInt32(float64 value) -> Option<int32>` |
| [std::core::toInt64](std-core.md#api-67) | `fn toInt64(float32 value) -> int64` |
| [std::core::toInt64](std-core.md#api-66) | `fn toInt64(float64 value) -> int64` |
| [std::core::toOptional](std-core.md#api-338) | `fn toOptional<T>(T &mut value) -> Option<T &mut>` |
| [std::core::toReference](std-core.md#api-337) | `fn toReference<T>(Option<T &mut> value) -> T &mut` |
| [std::core::tryFold](std-core.md#api-233) | `fn tryFold<T,A,E>(Iter<T> source, A initial, Result<A,E> fn(A, T) callback) -> Result<A,E>` |
| [std::core::tryGet](std-core.md#api-129) | `fn tryGet<T>(Any &const value) -> Option<T>` |
| [std::core::tryGetMut](std-core.md#api-131) | `fn tryGetMut<T>(Any &mut value) -> Option<T &mut>` |
| [std::core::tryGetReference](std-core.md#api-130) | `fn tryGetReference<T>(Any &const value) -> Option<T &const>` |
| [std::core::withBorrowAt](std-core.md#api-145) | `unsafe fn withBorrowAt<T>(RawPtr<T> pointer, void fn(T &mut) use)` |
| [std::core::zip](std-core.md#api-212) | `fn zip<T,U>(Iter<T> left, Iter<U> right) -> Iter<(T,U)>` |
| [std::crypto::hmacSha256](std-crypto.md#api-2) | `fn hmacSha256(String input, String key) -> Result<String,Error>` |
| [std::crypto::randomHex](std-crypto.md#api-0) | `fn randomHex(int64 count) -> Result<String,Error>` |
| [std::crypto::sha256](std-crypto.md#api-1) | `fn sha256(String input) -> Result<String,Error>` |
| [std::crypto::verifyEd25519](std-crypto.md#api-3) | `fn verifyEd25519(String input, String public_key, String signature) -> bool` |
| [std::gui::CustomWidget::blur](std-gui.md#api-183) | `fn blur()` |
| [std::gui::CustomWidget::bounds](std-gui.md#api-198) | `fn bounds() -> Rect` |
| [std::gui::CustomWidget::checked](std-gui.md#api-197) | `fn checked() -> bool` |
| [std::gui::CustomWidget::clearCallbacks](std-gui.md#api-180) | `fn clearCallbacks()` |
| [std::gui::CustomWidget::close](std-gui.md#api-181) | `fn close()` |
| [std::gui::CustomWidget::draw](std-gui.md#api-200) | `fn draw(Rect bounds) -> bool` |
| [std::gui::CustomWidget::emit](std-gui.md#api-202) | `fn emit(Event event) -> bool` |
| [std::gui::CustomWidget::enabled](std-gui.md#api-188) | `fn enabled() -> bool` |
| [std::gui::CustomWidget::focus](std-gui.md#api-182) | `fn focus() -> bool` |
| [std::gui::CustomWidget::handle](std-gui.md#api-201) | `fn handle(Event event) -> bool` |
| [std::gui::CustomWidget::hasFocus](std-gui.md#api-184) | `fn hasFocus() -> bool` |
| [std::gui::CustomWidget::id](std-gui.md#api-174) | `fn id() -> int64` |
| [std::gui::CustomWidget::isValid](std-gui.md#api-173) | `fn isValid() -> bool` |
| [std::gui::CustomWidget::number](std-gui.md#api-195) | `fn number() -> int64` |
| [std::gui::CustomWidget::off](std-gui.md#api-179) | `fn off(int64 id) -> bool` |
| [std::gui::CustomWidget::on](std-gui.md#api-177) | `fn on(String name, void fn(Event) callback) -> int64` |
| [std::gui::CustomWidget::onDraw](std-gui.md#api-175) | `fn onDraw(void fn(Rect) callback)` |
| [std::gui::CustomWidget::onEvent](std-gui.md#api-176) | `fn onEvent(void fn(Event) callback)` |
| [std::gui::CustomWidget::once](std-gui.md#api-178) | `fn once(String name, void fn(Event) callback) -> int64` |
| [std::gui::CustomWidget::setChecked](std-gui.md#api-196) | `fn setChecked(bool value) -> bool` |
| [std::gui::CustomWidget::setClipping](std-gui.md#api-199) | `fn setClipping(bool enabled)` |
| [std::gui::CustomWidget::setEnabled](std-gui.md#api-186) | `fn setEnabled(bool enabled) -> bool` |
| [std::gui::CustomWidget::setNumber](std-gui.md#api-194) | `fn setNumber(int64 value) -> bool` |
| [std::gui::CustomWidget::setRange](std-gui.md#api-191) | `fn setRange(float64 minimum, float64 maximum) -> bool` |
| [std::gui::CustomWidget::setText](std-gui.md#api-189) | `fn setText(String text) -> bool` |
| [std::gui::CustomWidget::setValue](std-gui.md#api-192) | `fn setValue(float64 value) -> bool` |
| [std::gui::CustomWidget::setVisible](std-gui.md#api-185) | `fn setVisible(bool visible) -> bool` |
| [std::gui::CustomWidget::text](std-gui.md#api-190) | `fn text() -> String` |
| [std::gui::CustomWidget::value](std-gui.md#api-193) | `fn value() -> float64` |
| [std::gui::CustomWidget::visible](std-gui.md#api-187) | `fn visible() -> bool` |
| [std::gui::Event::changed](std-gui.md#api-9) | `fn changed() -> bool` |
| [std::gui::Event::clicked](std-gui.md#api-10) | `fn clicked() -> bool` |
| [std::gui::Event::closed](std-gui.md#api-13) | `fn closed() -> bool` |
| [std::gui::Event::editingChanged](std-gui.md#api-12) | `fn editingChanged() -> bool` |
| [std::gui::Event::focusChanged](std-gui.md#api-17) | `fn focusChanged() -> bool` |
| [std::gui::Event::hovered](std-gui.md#api-16) | `fn hovered() -> bool` |
| [std::gui::Event::isValid](std-gui.md#api-7) | `fn isValid() -> bool` |
| [std::gui::Event::kind](std-gui.md#api-8) | `fn kind() -> EventKind` |
| [std::gui::Event::scrolled](std-gui.md#api-15) | `fn scrolled() -> bool` |
| [std::gui::Event::selectionChanged](std-gui.md#api-14) | `fn selectionChanged() -> bool` |
| [std::gui::Event::submitted](std-gui.md#api-11) | `fn submitted() -> bool` |
| [std::gui::EventBus::clear](std-gui.md#api-168) | `fn clear()` |
| [std::gui::EventBus::emit](std-gui.md#api-169) | `fn emit(Event event) -> int64` |
| [std::gui::EventBus::off](std-gui.md#api-167) | `fn off(int64 id) -> bool` |
| [std::gui::EventBus::on](std-gui.md#api-165) | `fn on(String name, void fn(Event) callback) -> int64` |
| [std::gui::EventBus::once](std-gui.md#api-166) | `fn once(String name, void fn(Event) callback) -> int64` |
| [std::gui::EventBus::pending](std-gui.md#api-171) | `fn pending() -> int64` |
| [std::gui::EventBus::post](std-gui.md#api-170) | `fn post(Event event) -> bool` |
| [std::gui::EventBus::pump](std-gui.md#api-172) | `fn pump(int64 maximum = 256) -> int64` |
| [std::gui::Point::at](std-gui.md#api-22) | `static fn at(float64 x, float64 y) -> Point` |
| [std::gui::Rect::at](std-gui.md#api-18) | `static fn at(float64 x, float64 y, float64 width, float64 height) -> Rect` |
| [std::gui::Rect::contains](std-gui.md#api-19) | `fn contains(float64 x, float64 y) -> bool` |
| [std::gui::Rect::intersection](std-gui.md#api-20) | `fn intersection(Rect other) -> Rect` |
| [std::gui::Rect::isValid](std-gui.md#api-21) | `fn isValid() -> bool` |
| [std::gui::Texture::close](std-gui.md#api-159) | `fn close()` |
| [std::gui::Texture::draw](std-gui.md#api-161) | `fn draw(Rect destination, uint32 tint = (uint32)4294967295) -> bool` |
| [std::gui::Texture::drawRegion](std-gui.md#api-162) | `fn drawRegion(Rect source, Rect destination, Point origin, float64 rotation, uint32 tint = (uint32)4294967295) -> bool` |
| [std::gui::Texture::isValid](std-gui.md#api-158) | `fn isValid() -> bool` |
| [std::gui::Texture::size](std-gui.md#api-160) | `fn size() -> Point` |
| [std::gui::Widget::beginContent](std-gui.md#api-105) | `fn beginContent() -> bool` |
| [std::gui::Widget::brightness](std-gui.md#api-99) | `fn brightness() -> float64` |
| [std::gui::Widget::checked](std-gui.md#api-74) | `fn checked() -> bool` |
| [std::gui::Widget::clearCallbacks](std-gui.md#api-57) | `fn clearCallbacks()` |
| [std::gui::Widget::close](std-gui.md#api-58) | `fn close()` |
| [std::gui::Widget::color](std-gui.md#api-95) | `fn color() -> uint32` |
| [std::gui::Widget::draw](std-gui.md#api-64) | `fn draw(Rect bounds) -> Event` |
| [std::gui::Widget::editing](std-gui.md#api-76) | `fn editing() -> bool` |
| [std::gui::Widget::enabled](std-gui.md#api-82) | `fn enabled() -> bool` |
| [std::gui::Widget::focusIndex](std-gui.md#api-90) | `fn focusIndex() -> int64` |
| [std::gui::Widget::hue](std-gui.md#api-97) | `fn hue() -> float64` |
| [std::gui::Widget::id](std-gui.md#api-56) | `fn id() -> int64` |
| [std::gui::Widget::isValid](std-gui.md#api-55) | `fn isValid() -> bool` |
| [std::gui::Widget::number](std-gui.md#api-86) | `fn number() -> int64` |
| [std::gui::Widget::onChange](std-gui.md#api-61) | `fn onChange(void fn(Event) callback)` |
| [std::gui::Widget::onClick](std-gui.md#api-60) | `fn onClick(void fn(Event) callback)` |
| [std::gui::Widget::onClose](std-gui.md#api-63) | `fn onClose(void fn(Event) callback)` |
| [std::gui::Widget::onEvent](std-gui.md#api-59) | `fn onEvent(void fn(Event) callback)` |
| [std::gui::Widget::onSubmit](std-gui.md#api-62) | `fn onSubmit(void fn(Event) callback)` |
| [std::gui::Widget::result](std-gui.md#api-87) | `fn result() -> int64` |
| [std::gui::Widget::saturation](std-gui.md#api-98) | `fn saturation() -> float64` |
| [std::gui::Widget::scrollIndex](std-gui.md#api-89) | `fn scrollIndex() -> int64` |
| [std::gui::Widget::scrollOffset](std-gui.md#api-103) | `fn scrollOffset() -> Point` |
| [std::gui::Widget::secret](std-gui.md#api-78) | `fn secret() -> bool` |
| [std::gui::Widget::selected](std-gui.md#api-84) | `fn selected() -> int64` |
| [std::gui::Widget::setButtons](std-gui.md#api-70) | `fn setButtons(String text) -> bool` |
| [std::gui::Widget::setChecked](std-gui.md#api-73) | `fn setChecked(bool value) -> bool` |
| [std::gui::Widget::setColor](std-gui.md#api-94) | `fn setColor(uint32 rgba) -> bool` |
| [std::gui::Widget::setContent](std-gui.md#api-101) | `fn setContent(Rect bounds) -> bool` |
| [std::gui::Widget::setEditing](std-gui.md#api-75) | `fn setEditing(bool value) -> bool` |
| [std::gui::Widget::setEnabled](std-gui.md#api-81) | `fn setEnabled(bool value) -> bool` |
| [std::gui::Widget::setHsv](std-gui.md#api-96) | `fn setHsv(float64 hue, float64 saturation, float64 brightness) -> bool` |
| [std::gui::Widget::setItems](std-gui.md#api-71) | `fn setItems(List<String> items) -> bool` |
| [std::gui::Widget::setLeftText](std-gui.md#api-67) | `fn setLeftText(String text) -> bool` |
| [std::gui::Widget::setMessage](std-gui.md#api-69) | `fn setMessage(String text) -> bool` |
| [std::gui::Widget::setNumber](std-gui.md#api-85) | `fn setNumber(int64 value) -> bool` |
| [std::gui::Widget::setRange](std-gui.md#api-91) | `fn setRange(float64 minimum, float64 maximum) -> bool` |
| [std::gui::Widget::setRightText](std-gui.md#api-68) | `fn setRightText(String text) -> bool` |
| [std::gui::Widget::setScrollIndex](std-gui.md#api-88) | `fn setScrollIndex(int64 value) -> bool` |
| [std::gui::Widget::setScrollOffset](std-gui.md#api-104) | `fn setScrollOffset(float64 x, float64 y) -> bool` |
| [std::gui::Widget::setSecret](std-gui.md#api-77) | `fn setSecret(bool value) -> bool` |
| [std::gui::Widget::setSelected](std-gui.md#api-83) | `fn setSelected(int64 value) -> bool` |
| [std::gui::Widget::setSpacing](std-gui.md#api-100) | `fn setSpacing(float64 spacing, int64 subdivisions) -> bool` |
| [std::gui::Widget::setText](std-gui.md#api-65) | `fn setText(String text) -> bool` |
| [std::gui::Widget::setTextCapacity](std-gui.md#api-72) | `fn setTextCapacity(int64 capacity) -> bool` |
| [std::gui::Widget::setValue](std-gui.md#api-92) | `fn setValue(float64 value) -> bool` |
| [std::gui::Widget::setVisible](std-gui.md#api-79) | `fn setVisible(bool value) -> bool` |
| [std::gui::Widget::text](std-gui.md#api-66) | `fn text() -> String` |
| [std::gui::Widget::value](std-gui.md#api-93) | `fn value() -> float64` |
| [std::gui::Widget::viewport](std-gui.md#api-102) | `fn viewport() -> Rect` |
| [std::gui::Widget::visible](std-gui.md#api-80) | `fn visible() -> bool` |
| [std::gui::beginClip](std-gui.md#api-44) | `fn beginClip(Rect bounds) -> bool` |
| [std::gui::beginFrame](std-gui.md#api-1) | `fn beginFrame() -> bool` |
| [std::gui::button](std-gui.md#api-115) | `Widget button(String text)` |
| [std::gui::button](std-gui.md#api-6) | `fn button(int32 x, int32 y, int32 width, int32 height, String text) -> bool` |
| [std::gui::checkBox](std-gui.md#api-120) | `Widget checkBox(String text)` |
| [std::gui::clipBounds](std-gui.md#api-146) | `fn clipBounds() -> Rect` |
| [std::gui::close](std-gui.md#api-3) | `fn close()` |
| [std::gui::colorBarAlpha](std-gui.md#api-138) | `Widget colorBarAlpha(String text)` |
| [std::gui::colorBarHue](std-gui.md#api-139) | `Widget colorBarHue(String text)` |
| [std::gui::colorPanel](std-gui.md#api-137) | `Widget colorPanel(String text)` |
| [std::gui::colorPanelHsv](std-gui.md#api-141) | `Widget colorPanelHsv(String text)` |
| [std::gui::colorPicker](std-gui.md#api-136) | `Widget colorPicker(String text)` |
| [std::gui::colorPickerHsv](std-gui.md#api-140) | `Widget colorPickerHsv(String text)` |
| [std::gui::comboBox](std-gui.md#api-121) | `Widget comboBox(String text)` |
| [std::gui::controlCount](std-gui.md#api-107) | `fn controlCount() -> int64` |
| [std::gui::controlName](std-gui.md#api-142) | `fn controlName(int64 index) -> String` |
| [std::gui::createControl](std-gui.md#api-106) | `fn createControl(int64 kind, String text) -> Widget` |
| [std::gui::customEvent](std-gui.md#api-164) | `fn customEvent(String name, String text = "", int64 code = 0, float64 value = 0) -> Event` |
| [std::gui::customWidget](std-gui.md#api-203) | `fn customWidget() -> CustomWidget` |
| [std::gui::dpiScale](std-gui.md#api-41) | `fn dpiScale() -> Point` |
| [std::gui::drawBezier](std-gui.md#api-154) | `fn drawBezier(Point start, Point first_control, Point second_control, Point end, float64 thickness, uint32 color) -> bool` |
| [std::gui::drawCircle](std-gui.md#api-150) | `fn drawCircle(Point center, float64 radius, uint32 color, float64 thickness = 0) -> bool` |
| [std::gui::drawEllipse](std-gui.md#api-151) | `fn drawEllipse(Point center, Point radius, uint32 color, bool outline = false) -> bool` |
| [std::gui::drawLine](std-gui.md#api-148) | `fn drawLine(Point start, Point end, float64 thickness, uint32 color) -> bool` |
| [std::gui::drawPixel](std-gui.md#api-147) | `fn drawPixel(Point point, uint32 color) -> bool` |
| [std::gui::drawPolygon](std-gui.md#api-153) | `fn drawPolygon(Point center, int64 sides, float64 radius, float64 rotation, uint32 color, float64 thickness = 0) -> bool` |
| [std::gui::drawRectangle](std-gui.md#api-149) | `fn drawRectangle(Rect bounds, uint32 color, float64 thickness = 0, float64 roundness = 0) -> bool` |
| [std::gui::drawRing](std-gui.md#api-155) | `fn drawRing(Point center, float64 inner_radius, float64 outer_radius, float64 start_angle, float64 end_angle, uint32 color) -> bool` |
| [std::gui::drawText](std-gui.md#api-156) | `fn drawText(String text, Point position, float64 size, uint32 color, float64 spacing = 1) -> bool` |
| [std::gui::drawTriangle](std-gui.md#api-152) | `fn drawTriangle(Point a, Point b, Point c, uint32 color, bool outline = false) -> bool` |
| [std::gui::dropdownBox](std-gui.md#api-122) | `Widget dropdownBox(String text)` |
| [std::gui::dummyRec](std-gui.md#api-130) | `Widget dummyRec(String text)` |
| [std::gui::enable](std-gui.md#api-45) | `fn enable(bool value) -> bool` |
| [std::gui::enableTooltips](std-gui.md#api-49) | `fn enableTooltips(bool value) -> bool` |
| [std::gui::endClip](std-gui.md#api-25) | `fn endClip()` |
| [std::gui::endFrame](std-gui.md#api-2) | `fn endFrame()` |
| [std::gui::focused](std-gui.md#api-42) | `fn focused() -> bool` |
| [std::gui::frameActive](std-gui.md#api-143) | `fn frameActive() -> bool` |
| [std::gui::frameCount](std-gui.md#api-145) | `fn frameCount() -> uint64` |
| [std::gui::frameTime](std-gui.md#api-38) | `fn frameTime() -> float64` |
| [std::gui::getStyle](std-gui.md#api-27) | `fn getStyle(int32 control, int32 property) -> int32` |
| [std::gui::grid](std-gui.md#api-131) | `Widget grid(String text)` |
| [std::gui::groupBox](std-gui.md#api-109) | `Widget groupBox(String text)` |
| [std::gui::height](std-gui.md#api-37) | `fn height() -> int64` |
| [std::gui::inputEnabled](std-gui.md#api-144) | `fn inputEnabled() -> bool` |
| [std::gui::label](std-gui.md#api-114) | `Widget label(String text)` |
| [std::gui::label](std-gui.md#api-5) | `fn label(int32 x, int32 y, int32 width, int32 height, String text)` |
| [std::gui::labelButton](std-gui.md#api-116) | `Widget labelButton(String text)` |
| [std::gui::line](std-gui.md#api-110) | `Widget line(String text)` |
| [std::gui::listView](std-gui.md#api-132) | `Widget listView(String text)` |
| [std::gui::listViewEx](std-gui.md#api-133) | `Widget listViewEx(String text)` |
| [std::gui::loadFont](std-gui.md#api-28) | `fn loadFont(String path, int32 size, String glyphs) -> bool` |
| [std::gui::loadTexture](std-gui.md#api-163) | `fn loadTexture(String path) -> Texture` |
| [std::gui::lock](std-gui.md#api-46) | `fn lock(bool value) -> bool` |
| [std::gui::measureText](std-gui.md#api-157) | `fn measureText(String text, float64 size, float64 spacing = 1) -> Point` |
| [std::gui::messageBox](std-gui.md#api-134) | `Widget messageBox(String text)` |
| [std::gui::mousePosition](std-gui.md#api-39) | `fn mousePosition() -> Point` |
| [std::gui::mouseWheel](std-gui.md#api-40) | `fn mouseWheel() -> Point` |
| [std::gui::open](std-gui.md#api-4) | `fn open(int32 width, int32 height, String title) -> bool` |
| [std::gui::open](std-gui.md#api-30) | `fn open(int64 width, int64 height, String title) -> bool` |
| [std::gui::openWindow](std-gui.md#api-29) | `fn openWindow(int64 width, int64 height, String title, int64 options) -> bool` |
| [std::gui::panel](std-gui.md#api-111) | `Widget panel(String text)` |
| [std::gui::pollEvent](std-gui.md#api-54) | `fn pollEvent() -> Event` |
| [std::gui::progressBar](std-gui.md#api-128) | `Widget progressBar(String text)` |
| [std::gui::requestClose](std-gui.md#api-23) | `fn requestClose()` |
| [std::gui::resetStyle](std-gui.md#api-50) | `fn resetStyle() -> bool` |
| [std::gui::rgba](std-gui.md#api-53) | `fn rgba(int64 red, int64 green, int64 blue, int64 alpha) -> uint32` |
| [std::gui::run](std-gui.md#api-205) | `fn run(void fn() draw)` |
| [std::gui::run](std-gui.md#api-204) | `fn run(void fn() draw, void fn(Event) onEvent)` |
| [std::gui::scrollPanel](std-gui.md#api-113) | `Widget scrollPanel(String text)` |
| [std::gui::setAlpha](std-gui.md#api-47) | `fn setAlpha(float64 value) -> bool` |
| [std::gui::setBackground](std-gui.md#api-24) | `fn setBackground(uint32 rgba)` |
| [std::gui::setExitKey](std-gui.md#api-33) | `fn setExitKey(int64 key) -> bool` |
| [std::gui::setFontSize](std-gui.md#api-51) | `fn setFontSize(int64 value) -> bool` |
| [std::gui::setMinSize](std-gui.md#api-34) | `fn setMinSize(int64 width, int64 height) -> bool` |
| [std::gui::setOpacity](std-gui.md#api-35) | `fn setOpacity(float64 value) -> bool` |
| [std::gui::setState](std-gui.md#api-48) | `fn setState(int64 value) -> bool` |
| [std::gui::setStyle](std-gui.md#api-26) | `fn setStyle(int32 control, int32 property, int32 value) -> bool` |
| [std::gui::setTargetFps](std-gui.md#api-32) | `fn setTargetFps(int64 fps) -> bool` |
| [std::gui::setTitle](std-gui.md#api-31) | `fn setTitle(String text) -> bool` |
| [std::gui::setTooltip](std-gui.md#api-52) | `fn setTooltip(String text) -> bool` |
| [std::gui::shouldClose](std-gui.md#api-0) | `fn shouldClose() -> bool` |
| [std::gui::slider](std-gui.md#api-126) | `Widget slider(String text)` |
| [std::gui::sliderBar](std-gui.md#api-127) | `Widget sliderBar(String text)` |
| [std::gui::spinner](std-gui.md#api-123) | `Widget spinner(String text)` |
| [std::gui::statusBar](std-gui.md#api-129) | `Widget statusBar(String text)` |
| [std::gui::tabBar](std-gui.md#api-112) | `Widget tabBar(String text)` |
| [std::gui::textBox](std-gui.md#api-125) | `Widget textBox(String text)` |
| [std::gui::textInputBox](std-gui.md#api-135) | `Widget textInputBox(String text)` |
| [std::gui::time](std-gui.md#api-43) | `fn time() -> float64` |
| [std::gui::toggle](std-gui.md#api-117) | `Widget toggle(String text)` |
| [std::gui::toggleGroup](std-gui.md#api-118) | `Widget toggleGroup(String text)` |
| [std::gui::toggleSlider](std-gui.md#api-119) | `Widget toggleSlider(String text)` |
| [std::gui::valueBox](std-gui.md#api-124) | `Widget valueBox(String text)` |
| [std::gui::width](std-gui.md#api-36) | `fn width() -> int64` |
| [std::gui::windowBox](std-gui.md#api-108) | `Widget windowBox(String text)` |
| [std::xml::XmlNode::attribute](std-xml.md#api-1) | `fn attribute(String name) -> Option<String>` |
| [std::xml::XmlNode::child](std-xml.md#api-3) | `fn child(int64 index) -> Option<XmlNode>` |
| [std::xml::XmlNode::childCount](std-xml.md#api-2) | `fn childCount() -> int64` |
| [std::xml::XmlNode::name](std-xml.md#api-0) | `fn name() -> String` |
| [std::xml::XmlNode::text](std-xml.md#api-4) | `fn text(int64 index) -> Option<String>` |
| [std::xml::escapeAttribute](std-xml.md#api-7) | `fn escapeAttribute(String value) -> String` |
| [std::xml::escapeText](std-xml.md#api-6) | `fn escapeText(String value) -> String` |
| [std::xml::parse](std-xml.md#api-5) | `fn parse(String text) -> Result<XmlNode,Error>` |
