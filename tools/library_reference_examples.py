"""库参考页对应的完整参考程序；复用正式样例，防止文档代码与测试代码分叉。"""
EXAMPLES = {
    'std::gui': 'example/desktop-gui/demo.lep',
    'std::audio': 'example/desktop-gui/audio.lep',
    'std::xml': 'example/xml/demo.lep',
    'std::crypto': 'example/crypto/demo.lep',
    'std::core': 'example/samples/std_core.lep',
}

# 同模块的新接口复用正式样例，仍由同一生成器写入网页和内嵌数据。
SUPPLEMENTAL = {
    'std::core': ['example/samples/std_read_lines.lep', 'example/samples/iter_pipeline.lep'],
}
