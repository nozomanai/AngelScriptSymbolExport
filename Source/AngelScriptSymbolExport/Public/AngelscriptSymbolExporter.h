#pragma once

#include <angelscript.h>

#include "CoreMinimal.h"
#include "AngelscriptSymbolExporter.generated.h"



class asITypeInfo;
class asIScriptFunction;
class asIScriptEngine;

/**
 * 委托参数信息
 */
struct FDelegateParamInfo
{
	FString Name;
	FString TypeName;
};

/**
 * 委托签名信息
 * 用于缓存委托类型的签名，以便在属性/参数上方添加签名注释
 */
struct FDelegateSignature
{
	bool bIsEvent = false;
	bool bIsDelegate = false;
	FString ReturnType;
	TArray<FDelegateParamInfo> Params;
};

/**
 * 符号导出结果结构体
 * 用于存储导出操作的统计信息和错误
 */
USTRUCT(BlueprintType)
struct FAngelscriptExportResult
{
	GENERATED_BODY()

	/** 成功导出的符号数量 */
	UPROPERTY(BlueprintReadWrite, Category = "AngelscriptExport")
	int32 ExportedCount = 0;

	/** 跳过的符号数量 */
	UPROPERTY(BlueprintReadWrite, Category = "AngelscriptExport")
	int32 SkippedCount = 0;

	/** 跳过的符号名称列表 */
	UPROPERTY(BlueprintReadWrite, Category = "AngelscriptExport")
	TArray<FString> SkippedSymbols;

	/** 导出过程中的错误信息 */
	UPROPERTY(BlueprintReadWrite, Category = "AngelscriptExport")
	TArray<FString> Errors;
};


/**
 * Angelscript 符号导出器
 * 用于将 Angelscript 引擎中的类型、枚举、全局函数导出为 .as 文件
 */
UCLASS(BlueprintType)
class UAngelscriptSymbolExporter : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * 导出符号到指定路径
	 * @param ExportBasePath 导出基础路径，例如 D:\Export
	 * @return 导出结果，包含导出计数、跳过计数、错误信息等
	 */
	UFUNCTION(BlueprintCallable, Category = "AngelscriptExport")
	static FAngelscriptExportResult ExportSymbols(const FString& ExportBasePath);
	
	UFUNCTION(BlueprintCallable, Category = "Angelscript", Exec)
	static void ExportAngelScriptSymbols(const FString& ExportBasePath);

private:
	/**
	 * 获取类型的 C++ 头文件路径
	 * @param Type Angelscript 类型信息
	 * @return 头文件路径，如果无法获取则返回空字符串
	 */
	static FString GetCppHeaderForType(asITypeInfo* Type);

	/**
	 * 获取枚举类型的 C++ 头文件路径
	 * @param EnumType Angelscript 枚举类型信息
	 * @return 头文件路径，如果无法获取则返回空字符串
	 */
	static FString GetCppHeaderForEnum(asITypeInfo* EnumType);

	/**
	 * 根据 C++ 头文件路径计算导出文件路径
	 * @param CppHeader C++ 头文件路径，例如 ../../../Engine/Source/Runtime/Engine/Classes/GameFramework/Actor.h
	 * @param ExportBasePath 导出基础路径，例如 D:\Export
	 * @return 导出文件路径，例如 D:\Export\AngelScript\Engine\Source\Runtime\Engine\Classes\GameFramework\Actor.as
	 */
	static FString CalculateExportPath(const FString& CppHeader, const FString& ExportBasePath);

	/**
	 * 生成类型的 .as 文件内容
	 * @param Type Angelscript 类型信息
	 * @param Engine Angelscript 引擎
	 * @return 生成的 AngelScript 格式字符串
	 */
	static FString GenerateTypeContent(asITypeInfo* Type, asIScriptEngine* Engine);

	/**
	 * 生成枚举类型的 .as 文件内容
	 * @param EnumType Angelscript 枚举类型信息
	 * @param Engine Angelscript 引擎
	 * @return 生成的 AngelScript 格式字符串
	 */
	static FString GenerateEnumContent(asITypeInfo* EnumType, asIScriptEngine* Engine);

	/**
	 * 生成命名空间的 .as 文件内容（全局函数）
	 * @param Namespace 命名空间名称
	 * @param Engine Angelscript 引擎
	 * @return 生成的 AngelScript 格式字符串
	 */
	static FString GenerateNamespaceContent(const FString& Namespace, asIScriptEngine* Engine);

	/**
	 * 判断是否应该跳过该类型
	 * @param Type Angelscript 类型信息
	 * @param TypeName 类型名称
	 * @return true 表示应该跳过，false 表示不跳过
	 */
	static bool ShouldSkipType(asITypeInfo* Type, const FString& TypeName);

	/**
	 * 判断类型是否是 Event（多播委托）
	 * 通过检查是否有 Broadcast 方法来判断
	 * @param Type Angelscript 类型信息
	 * @return true 表示是 Event 类型
	 */
	static bool IsEventType(asITypeInfo* Type);

	/**
	 * 判断类型是否是 Delegate（单播委托）
	 * 通过检查是否有 ExecuteIfBound 方法来判断
	 * @param Type Angelscript 类型信息
	 * @return true 表示是 Delegate 类型
	 */
	static bool IsDelegateType(asITypeInfo* Type);

	/**
	 * 判断类型是否是枚举类型
	 * 通过检查 asOBJ_ENUM 标志位来判断
	 * @param Type Angelscript 类型信息
	 * @return true 表示是枚举类型
	 */
	static bool IsEnumType(asITypeInfo* Type);

	/**
	 * 获取类型声明字符串
	 * @param TypeId 类型 ID
	 * @param Engine Angelscript 引擎
	 * @param Flags 类型标志（可选）
	 * @return 类型声明字符串
	 */
	static FString GetDecl(int TypeId, asIScriptEngine* Engine, asDWORD* Flags = nullptr);

	/**
	 * 格式化方法签名
	 * @param Func Angelscript 函数信息
	 * @param Engine Angelscript 引擎
	 * @return 方法签名字符串，例如 "void Foo(int32 A, FString B)"
	 */
	static FString FormatMethodSignature(asIScriptFunction* Func, asIScriptEngine* Engine);

	/**
	 * 格式化构造函数签名
	 * @param Func Angelscript 函数信息
	 * @param Engine Angelscript 引擎
	 * @param TypeName 类型名称（作为构造函数名）
	 * @return 构造函数签名字符串，例如 "FVector(float X, float Y, float Z)"
	 */
	static FString FormatConstructorSignature(asIScriptFunction* Func, asIScriptEngine* Engine, const FString& TypeName);

	/**
	 * 预处理所有委托类型，缓存签名信息
	 * @param Engine Angelscript 引擎
	 */
	static void CacheDelegateSignatures(asIScriptEngine* Engine);

	/**
	 * 从签名方法提取委托签名信息
	 * @param Func 签名方法（Broadcast 或 ExecuteIfBound）
	 * @param Engine Angelscript 引擎
	 * @return 委托签名信息
	 */
	static FDelegateSignature ExtractDelegateSignature(asIScriptFunction* Func, asIScriptEngine* Engine);

	/**
	 * 生成委托签名注释行
	 * @param TypeName 委托类型名称
	 * @return 签名注释行，如 "// [Event] void Broadcast(int32 Count)"
	 */
	static FString FormatDelegateSignatureComment(const FString& TypeName);

	/** 委托签名缓存：类型名 -> 签名信息 */
	static TMap<FString, FDelegateSignature> DelegateSignatureCache;
};
