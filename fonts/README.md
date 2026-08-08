# Noto Sans CJK SC 字体存档

## GB2312 全量 (6763 字)

| 文件 | 尺寸 | 文件大小 |
|------|------|---------|
| `noto_cjk_full_14px.c` | 14px | 15MB |
| `noto_cjk_full_20px.c` | 20px | 26MB |

## GB2312 一级字 (3755 字)

| 文件 | 尺寸 | 文件大小 |
|------|------|---------|
| `noto_cjk_l1_14px.c` | 14px | 2.6MB |
| `noto_cjk_l1_20px.c` | 20px | 4.6MB |

## 使用方式

将需要的 `.c` 文件复制到 `src/`，然后：

```cpp
// 声明字体
LV_FONT_DECLARE(noto_cjk_l1_14px);

// 使用
lv_obj_set_style_text_font(label, &noto_cjk_l1_14px, 0);
```

## 建议

- GB2312 一级字（3755 字）覆盖 99% 日常用字，14px 仅 2.6MB，是实用选择
- 全量版（6763 字）覆盖 GB2312 全部字符，但文件较大
- 当前项目使用 LVGL 内置 SimSun 16px（1000 字，零额外空间），如需更全字体可替换