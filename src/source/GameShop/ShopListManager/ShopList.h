/**************************************************************************************************

스크립트 목록 최 상위 객체

카테고리 목록, 패키지 목록, 상품(속성) 목록을 가지고 있다.

**************************************************************************************************/

#pragma once

#include <iosfwd>
#include <string>

#include "ShopPackage.h"
#include "ShopProduct.h"

#include "ShopCategoryList.h"
#include "ShopPackageList.h"
#include "ShopProductList.h"

class CShopList
{
public:
    CShopList();
    virtual ~CShopList();

    WZResult LoadCategroy(const wchar_t* szFilePath);
    WZResult LoadPackage(const wchar_t* szFilePath);
    WZResult LoadProduct(const wchar_t* szFilePath);

    CShopCategoryList* GetCategoryListPtr()
    {
        return m_CategoryListPtr;
    }; // 카테고리 목록 가져온다.
    CShopPackageList* GetPackageListPtr()
    {
        return m_PackageListPtr;
    }; // 패키지 목록 가져온다.
    CShopProductList* GetProductListPtr()
    {
        return m_ProductListPtr;
    }; // 상품(속성) 목록 가져온다.

    void SetCategoryListPtr(CShopCategoryList* CategoryListPtr);
    void SetPackageListPtr(CShopPackageList* PackagePtr);
    void SetProductListPtr(CShopProductList* ProductListPtr);

private:
    CShopCategoryList* m_CategoryListPtr;
    CShopPackageList* m_PackageListPtr;
    CShopProductList* m_ProductListPtr;

    // The bytes of a script file, through the content layer; false when it can't be read.
    bool ReadScript(const wchar_t* szFilePath, std::string& bytes);
    // The encoding by the byte order mark: UTF-8, UTF-16LE, or the system's code page without one.
    static FILE_ENCODE GetFileEncoding(const std::string& bytes);
    // The next line of a script in the encoding, without its line break and byte order mark; false at the end.
    bool ReadLine(std::istream& stream, FILE_ENCODE encode, std::wstring& line);
    std::wstring GetDecodedString(const char* buffer, FILE_ENCODE encode);
};