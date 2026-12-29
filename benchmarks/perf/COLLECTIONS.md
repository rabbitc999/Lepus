# 集合负载

<!-- LANGUAGE NAVIGATION -->
[English（中文原文）](COLLECTIONS.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

List 从空容器追加 400000 个整数，再按下标顺序归并。Map/Set 各处理 20000 个键，包括增长、重复插入或覆盖、命中和缺失查询、每隔三个键删除、重新插入与按原键顺序归并。不预留容量，不修改各语言默认哈希策略。

键为 (index * 65537 + seed * 17) % 1000000007 + 1000000007；缺失查询使用相反数。当前统一测试说明见 [README](../current/README.md)。
