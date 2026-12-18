#include <gtest/gtest.h>
#include "epub.h"

TEST(Epub, ResolveRelative)
{
    EXPECT_EQ(EpubResolve(L"OEBPS/text/p1.xhtml", "../image/001.jpg"), L"OEBPS/image/001.jpg");
    EXPECT_EQ(EpubResolve(L"OEBPS/content.opf", "image/001.jpg"), L"OEBPS/image/001.jpg");
    EXPECT_EQ(EpubResolve(L"content.opf", "./a/b.png"), L"a/b.png");
    EXPECT_EQ(EpubResolve(L"OEBPS/content.opf", "/root.jpg"), L"root.jpg");
    EXPECT_EQ(EpubResolve(L"OEBPS\\text\\p1.xhtml", "..\\img\\x.jpg"), L"OEBPS/img/x.jpg");
}

TEST(Epub, ResolvePercentFragmentAndOutside)
{
    EXPECT_EQ(EpubResolve(L"OEBPS/p.xhtml", "my%20image.jpg#frag"), L"OEBPS/my image.jpg");
    EXPECT_EQ(EpubResolve(L"OEBPS/p.xhtml", "%E7%94%BB%E5%83%8F.jpg"), L"OEBPS/画像.jpg");
    EXPECT_EQ(EpubResolve(L"p.xhtml", "../../x.jpg"), L"");
    EXPECT_EQ(EpubResolve(L"p.xhtml", "http://example.com/x.jpg"), L"");
    EXPECT_EQ(EpubResolve(L"p.xhtml", "#only"), L"");
}

TEST(Epub, RootfilePath)
{
    const std::string xml =
        "<?xml version=\"1.0\"?>\n<container version=\"1.0\" xmlns=\"urn:oasis:names:tc:opendocument:xmlns:container\">"
        "<rootfiles><rootfile full-path=\"item/standard.opf\" media-type=\"application/oebps-package+xml\"/></rootfiles></container>";
    EXPECT_EQ(EpubRootfilePath(xml), L"item/standard.opf");
    EXPECT_EQ(EpubRootfilePath("<container></container>"), L"");
    EXPECT_EQ(EpubRootfilePath("<rootfile full-path="), L""); // 壊れていても落ちない
}

TEST(Epub, SpineOrderFollowsItemrefs)
{
    const std::string opf =
        "<package><manifest>"
        "<item id=\"p2\" href=\"xhtml/p-002.xhtml\" media-type=\"application/xhtml+xml\"/>"
        "<item id=\"p1\" href=\"xhtml/p-001.xhtml\" media-type=\"application/xhtml+xml\"/>"
        "<item id=\"cover\" href=\"image/cover.jpg\" media-type=\"image/jpeg\"/>"
        "<item id=\"svgp\" href=\"p.svg\" media-type=\"image/svg+xml\"/>"
        "</manifest><spine page-progression-direction=\"rtl\">"
        "<itemref idref=\"cover\"/><itemref idref=\"p1\"/><itemref idref=\"missing\"/><itemref idref=\"p2\"/><itemref idref=\"svgp\"/>"
        "</spine></package>";
    auto items = EpubSpineItems(opf, L"item/standard.opf");
    ASSERT_EQ(items.size(), 4u);
    EXPECT_EQ(items[0].path, L"item/image/cover.jpg");
    EXPECT_TRUE(items[0].image);
    EXPECT_EQ(items[1].path, L"item/xhtml/p-001.xhtml");
    EXPECT_FALSE(items[1].image);
    EXPECT_EQ(items[2].path, L"item/xhtml/p-002.xhtml");
    EXPECT_EQ(items[3].path, L"item/p.svg");
    EXPECT_FALSE(items[3].image); // SVG は中の image を探す
}

TEST(Epub, SpineWithPrefixesAndSingleQuotes)
{
    const std::string opf =
        "<opf:package><opf:manifest><opf:item id='a' href='a&amp;b.jpg' media-type='image/png'/></opf:manifest>"
        "<opf:spine><opf:itemref idref='a'/></opf:spine></opf:package>";
    auto items = EpubSpineItems(opf, L"content.opf");
    ASSERT_EQ(items.size(), 1u);
    EXPECT_EQ(items[0].path, L"a&b.jpg");
}

TEST(Epub, FirstImageImgAndSvg)
{
    EXPECT_EQ(EpubFirstImage("<html><body><!-- <img src=\"no.jpg\"/> --><img class=\"x\" src=\"../image/i-001.jpg\" alt=\"\"/>"
                             "<img src=\"../image/i-002.jpg\"/></body></html>", L"item/xhtml/p-001.xhtml"),
              L"item/image/i-001.jpg");
    EXPECT_EQ(EpubFirstImage("<svg xmlns:xlink=\"http://www.w3.org/1999/xlink\" viewBox=\"0 0 100 100\">"
                             "<image width=\"100\" height=\"100\" xlink:href=\"../image/p.jpg\"/></svg>", L"item/xhtml/p.xhtml"),
              L"item/image/p.jpg");
    EXPECT_EQ(EpubFirstImage("<html><body><p>text only</p></body></html>", L"p.xhtml"), L"");
}
