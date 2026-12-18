# PP-OCRv6 ncnn Tiny Pot 插件源码包

当前目录包含插件外壳和 GitHub Actions 编译配置。

## 文件

- `info.json`：Pot 插件声明
- `main.js`：Pot 识别入口，调用本地 `ocr.exe`
- `icon.svg`：插件图标
- `config_tiny.json`：PP-OCRv6 tiny ncnn 配置（关闭方向分类以减小体积/延迟）
- `actions-workflow.yml`：云端编译 Windows `ocr.exe` 并打包 `.potext` 的 workflow
- `README.md`：本说明

## 云端编译

由于本机无 CMake/MSVC/MinGW/Rust 工具链，采用 GitHub Actions 编译：

1. 在 GitHub 创建一个公开仓库（例如 `ppocrv6-ncnn-pot`）。
2. 把 `actions-workflow.yml` 上传为仓库根目录下的 `.github/workflows/build.yml`。
3. 提交后 Actions 会自动运行；也可在 Actions 页面手动触发 `workflow_dispatch`。
4. 编译完成后，在 Release `plugin-v0.1` 下载 `plugin.com.custom.ppocrv6ncnn.potext`。

workflow 会做：
- 拉取 Avafly/PaddleOCR-ncnn-CPP v0.3.1 源码
- 下载 v6 tiny 模型与字典
- 用 vcpkg 安装 OpenCV/ncnn
- 编译 `main.exe`
- 组装 Pot 插件目录并打包 `.potext`

## 本地文件用途

`build\plugin` 里的文件是插件最终内容模板；`config_tiny.json` 中模型路径为相对路径，因为 Pot 的 `run_binary()` 会把工作目录切到插件目录。

## 已知限制

- 第一版只保证中文简体和英文模型路径（语言映射映射到中/英字典）。
- 方向分类模型虽被禁用，但源码初始化时仍会加载 cls 模型，因此 workflow 仍打包 cls 模型。
- 未在本机实测生成的 `.potext`，因为本机没有编译器。
