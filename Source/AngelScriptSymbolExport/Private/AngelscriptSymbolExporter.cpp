#include "AngelscriptSymbolExporter.h"
#include "AngelscriptManager.h"
#include "AngelscriptDocs.h"
#include "AngelscriptType.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "HAL/PlatformFileManager.h"

#if WITH_EDITOR
#include "SourceCodeNavigation.h"
#endif

#include "JsonObjectConverter.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "AngelscriptManager.h"
#include "as_scriptfunction.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_property.h"
#include "EndAngelscriptHeaders.h"

DEFINE_LOG_CATEGORY_STATIC(LogAngelscriptExporter, Log, All);

/** 委托签名缓存 */
TMap<FString, FDelegateSignature> UAngelscriptSymbolExporter::DelegateSignatureCache;

/** 内置类型到头文件路径的映射表 */
static TMap<FString, FString> G_BuiltinTypeHeaderMap;

/**
 * 获取内置类型头文件映射表
 * 这些类型没有 UScriptStruct/UClass 关联，需要手动指定头文件路径
 */
static const TMap<FString, FString>& GetBuiltinTypeHeaderMap()
{
	if (G_BuiltinTypeHeaderMap.Num() == 0)
	{
		G_BuiltinTypeHeaderMap.Add(TEXT("FString"), TEXT("../../../Engine/Source/Runtime/Core/Public/Containers/UnrealString.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FName"), TEXT("../../../Engine/Source/Runtime/Core/Public/UObject/NameTypes.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FText"), TEXT("../../../Engine/Source/Runtime/Core/Public/Internationalization/Text.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TArray"), TEXT("../../../Engine/Source/Runtime/Core/Public/Containers/Array.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TMap"), TEXT("../../../Engine/Source/Runtime/Core/Public/Containers/Map.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TSet"), TEXT("../../../Engine/Source/Runtime/Core/Public/Containers/Set.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TWeakObjectPtr"), TEXT("../../../Engine/Source/Runtime/Core/Public/UObject/WeakObjectPtr.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TSoftObjectPtr"), TEXT("../../../Engine/Source/Runtime/Core/Public/UObject/SoftObjectPtr.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TSubclassOf"), TEXT("../../../Engine/Source/Runtime/Core/Public/UObject/Class.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TObjectPtr"), TEXT("../../../Engine/Source/Runtime/Core/Public/UObject/ObjectPtr.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TSoftClassPtr"), TEXT("../../../Engine/Source/Runtime/Core/Public/UObject/SoftObjectPtr.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("TOptional"), TEXT("../../../Engine/Source/Runtime/Core/Public/Misc/Optional.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FQuat4f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Quat.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FVector4f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Vector4.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FVector3f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Vector.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FVector2f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Vector2D.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FIntVector4"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/IntVector.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FIntPoint"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/IntPoint.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FIntVector2"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/IntVector.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FBox3f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Box.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FSphere3f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Sphere.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FSphere"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Sphere.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FRotator3f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Rotator.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FTransform3f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/Transform.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FBoxSphereBounds3f"), TEXT("../../../Engine/Source/Runtime/Core/Public/Math/BoxSphereBounds.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FNumberFormattingOptions"), TEXT("../../../Engine/Source/Runtime/Core/Public/Internationalization/Text.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FFormatArgumentValue"), TEXT("../../../Engine/Source/Runtime/Core/Public/Internationalization/Text.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("ETextIdenticalModeFlags"), TEXT("../../../Engine/Source/Runtime/Core/Public/Internationalization/Text.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("ETextComparisonLevel"), TEXT("../../../Engine/Source/Runtime/Core/Public/Internationalization/TextComparison.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EStringTableLoadingPolicy"), TEXT("../../../Engine/Source/Runtime/Core/Public/Internationalization/StringTableCoreFwd.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EGuidFormats"), TEXT("../../../Engine/Source/Runtime/Core/Public/Misc/Guid.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EHashOptions"), TEXT("../../../Engine/Source/Runtime/Core/Public/Misc/FileHelper.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EEncodingOptions"), TEXT("../../../Engine/Source/Runtime/Core/Public/Misc/FileHelper.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EFileWrite"), TEXT("../../../Engine/Source/Runtime/Core/Public/HAL/FileManager.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EFileRead"), TEXT("../../../Engine/Source/Runtime/Core/Public/HAL/FileManager.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FScopeCycleCounter"), TEXT("../../../Engine/Source/Runtime/Core/Public/Stats/StatsSystemTypes.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FMemoryReader"), TEXT("../../../Engine/Source/Runtime/Core/Public/Serialization/MemoryReader.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FJsonValue"), TEXT("../../../Engine/Source/Runtime/Json/Public/Dom/JsonValue.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FJsonObject"), TEXT("../../../Engine/Source/Runtime/Json/Public/Dom/JsonObject.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EJson"), TEXT("../../../Engine/Source/Runtime/Json/Public/Serialization/JsonTypes.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EJsonToken"), TEXT("../../../Engine/Source/Runtime/Json/Public/Serialization/JsonTypes.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EJsonNotation"), TEXT("../../../Engine/Source/Runtime/Json/Public/Serialization/JsonTypes.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("UObjectRedirector"), TEXT("../../../Engine/Source/Runtime/Core/Public/UObject/ObjectRedirector.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EGetByNameFlags"), TEXT("../../../Engine/Source/Runtime/Core/Public/UObject/Class.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FCollisionShape"), TEXT("../../../Engine/Source/Runtime/PhysicsCore/Public/CollisionShape.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("ECollisionShape"), TEXT("../../../Engine/Source/Runtime/PhysicsCore/Public/CollisionShape.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FCollisionQueryParams"), TEXT("../../../Engine/Source/Runtime/Engine/Public/CollisionQueryParams.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FCollisionObjectQueryParams"), TEXT("../../../Engine/Source/Runtime/Engine/Public/CollisionQueryParams.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FCollisionResponseParams"), TEXT("../../../Engine/Source/Runtime/Engine/Public/CollisionQueryParams.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FCollisionEnabledMask"), TEXT("../../../Engine/Source/Runtime/Engine/Classes/Engine/EngineTypes.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FComponentQueryParams"), TEXT("../../../Engine/Source/Runtime/Engine/Public/CollisionQueryParams.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EQueryMobilityType"), TEXT("../../../Engine/Source/Runtime/Engine/Public/CollisionQueryParams.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FTraceHandle"), TEXT("../../../Engine/Source/Runtime/Engine/Public/WorldCollision.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FTraceDatum"), TEXT("../../../Engine/Source/Runtime/Engine/Public/WorldCollision.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FOverlapDatum"), TEXT("../../../Engine/Source/Runtime/Engine/Public/WorldCollision.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EAsyncTraceType"), TEXT("../../../Engine/Source/Runtime/Engine/Public/WorldCollision.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FScopedMovementUpdate"), TEXT("../../../Engine/Source/Runtime/Engine/Public/Engine/ScopedMovementUpdate.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("ENetMode"), TEXT("../../../Engine/Source/Runtime/Engine/Classes/Engine/EngineBaseTypes.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("EWorldType"), TEXT("../../../Engine/Source/Runtime/Engine/Classes/Engine/EngineTypes.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FConsoleVariable"), TEXT("../../../Engine/Source/Runtime/Core/Public/HAL/IConsoleManager.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FConsoleCommand"), TEXT("../../../Engine/Source/Runtime/Core/Public/HAL/IConsoleManager.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FInputBindingHandle"), TEXT("../../../Engine/Plugins/EnhancedInput/Source/EnhancedInput/Public/EnhancedInputComponent.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FInputDebugKeyBinding"), TEXT("../../../Engine/Plugins/EnhancedInput/Source/EnhancedInput/Public/EnhancedInputComponent.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FEnhancedInputActionEventBinding"), TEXT("../../../Engine/Plugins/EnhancedInput/Source/EnhancedInput/Public/EnhancedInputComponent.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FEnhancedInputActionValueBinding"), TEXT("../../../Engine/Plugins/EnhancedInput/Source/EnhancedInput/Public/EnhancedInputComponent.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FUnitTest"), TEXT("../../../Engine/Test.h"));
		G_BuiltinTypeHeaderMap.Add(TEXT("FIntegrationTest"), TEXT("../../../Engine/Test.h"));
	}
	return G_BuiltinTypeHeaderMap;
}

/**
 * 导出符号到指定路径
 * 主导出函数，遍历所有类型、枚举、全局函数并生成 .as 文件
 */
FAngelscriptExportResult UAngelscriptSymbolExporter::ExportSymbols(const FString& ExportBasePath)
{
	FAngelscriptExportResult Result;

	// 符号导出仅在编辑器构建中可用
#if !WITH_EDITOR
	Result.Errors.Add(TEXT("Symbol export is only available in editor builds"));
	return Result;
#endif

	// 检查 Angelscript 引擎是否已初始化
	auto* ScriptEngine = FAngelscriptManager::Get().Engine;
	if (ScriptEngine == nullptr)
	{
		Result.Errors.Add(TEXT("Angelscript engine not initialized"));
		return Result;
	}

	double StartTime = FPlatformTime::Seconds();

	// 预处理：缓存所有委托类型的签名
	CacheDelegateSignatures(ScriptEngine);

	// 按 cppHeader 分组存储内容
	TMap<FString, FString> ContentByHeader;

	// 类型名到 cppHeader 的映射（用于 MixIn 全局函数）
	TMap<FString, FString> TypeNameToHeader;

	// 遍历所有类型（类和结构体）
	int32 TypeCount = ScriptEngine->GetObjectTypeCount();
	for (int32 TypeIndex = 0; TypeIndex < TypeCount; ++TypeIndex)
	{
		auto* ScriptType = ScriptEngine->GetObjectTypeByIndex(TypeIndex);
		FString TypeName = ANSI_TO_TCHAR(ScriptType->GetName());

		// 跳过空名称或以 '_' 开头的内部类型
		if (TypeName.IsEmpty() || TypeName[0] == '_')
			continue;

		// 检查是否应该跳过该类型
		if (ShouldSkipType(ScriptType, TypeName))
		{
			Result.SkippedCount++;
			Result.SkippedSymbols.Add(TypeName);
			continue;
		}

		// 获取类型的 C++ 头文件路径
		FString CppHeader = GetCppHeaderForType(ScriptType);
		
		// 无头文件的非事件和委托，统一导出到特定目录
		if (CppHeader.IsEmpty())
		{
			if (!IsEventType(ScriptType) && !IsDelegateType(ScriptType))
			{
				CppHeader = "Bindings/" + TypeName + ".h";
			}
		}
		
		// 无法获取头文件路径，跳过该类型
		if (CppHeader.IsEmpty())
		{
			// 符合 ts 端的 isEvent 或 isDelegate，直接跳过，不是某个类的成员变量
			if (IsEventType(ScriptType) || IsDelegateType(ScriptType))
			{
				continue;
			}

			Result.SkippedCount++;
			Result.SkippedSymbols.Add(FString::Printf(TEXT("%s (no header)"), *TypeName));
			continue;
		}

		// 如果头文件路径包含 Private 目录，跳过该类型的导出
		if (CppHeader.Replace(TEXT("\\"), TEXT("/")).Contains(TEXT("/Private/")))
		{
			Result.SkippedCount++;
			Result.SkippedSymbols.Add(FString::Printf(TEXT("%s (private header)"), *TypeName));
			continue;
		}

		// 记录类型名到头文件的映射（用于 MixIn 全局函数）
		TypeNameToHeader.Add(TypeName, CppHeader);

		// 生成类型内容
		FString Content = GenerateTypeContent(ScriptType, ScriptEngine);
		if (Content.IsEmpty())
			continue;

		// 按头文件路径分组存储
		FString& ExistingContent = ContentByHeader.FindOrAdd(CppHeader);
		ExistingContent += Content;
		Result.ExportedCount++;
	}

	// 遍历所有枚举类型
	int32 EnumCount = ScriptEngine->GetEnumCount();
	for (int32 EnumIndex = 0; EnumIndex < EnumCount; ++EnumIndex)
	{
		auto* EnumType = ScriptEngine->GetEnumByIndex(EnumIndex);
		FString EnumName = ANSI_TO_TCHAR(EnumType->GetName());

		// 跳过以 "__" 开头的内部枚举
		if (EnumName.IsEmpty() || EnumName.StartsWith(TEXT("__")))
			continue;

		// 获取枚举的 C++ 头文件路径
		FString CppHeader = GetCppHeaderForEnum(EnumType);

		// 如果头文件路径包含 Private 目录，跳过该类型的导出
		if (CppHeader.Replace(TEXT("\\"), TEXT("/")).Contains(TEXT("/Private/")))
		{
			Result.SkippedCount++;
			Result.SkippedSymbols.Add(FString::Printf(TEXT("%s (private header)"), *EnumName));
			continue;
		}

		// 无头文件的枚举，统一导出到特定目录
		if (CppHeader.IsEmpty() && IsEnumType(EnumType))
		{
			CppHeader = "Bindings/" + EnumName + ".h";
		}
		
		if (CppHeader.IsEmpty())
		{
			Result.SkippedCount++;
			Result.SkippedSymbols.Add(FString::Printf(TEXT("%s (enum, no header)"), *EnumName));
			continue;
		}

		// 生成枚举内容
		FString Content = GenerateEnumContent(EnumType, ScriptEngine);
		if (Content.IsEmpty())
			continue;

		FString& ExistingContent = ContentByHeader.FindOrAdd(CppHeader);
		ExistingContent += Content;
		Result.ExportedCount++;
	}

	// 按命名空间分组全局函数
	TSet<FString> AllNamespaces;

	int32 GlobalFuncCount = ScriptEngine->GetGlobalFunctionCount();
	for (int32 FuncIndex = 0; FuncIndex < GlobalFuncCount; ++FuncIndex)
	{
		auto* Func = ScriptEngine->GetGlobalFunctionByIndex(FuncIndex);
		FString Namespace = ANSI_TO_TCHAR(Func->GetNamespace());
		AllNamespaces.Add(Namespace);
	}

	int32 GlobalVarCount = ScriptEngine->registeredGlobalProps.GetLength();
	for (int32 VarIndex = 0; VarIndex < GlobalVarCount; ++VarIndex)
	{
		asCGlobalProperty* GlobalProp = ScriptEngine->registeredGlobalProps[VarIndex];
		if (GlobalProp == nullptr)
			continue;
		FString Namespace = ANSI_TO_TCHAR(GlobalProp->nameSpace->GetName());
		AllNamespaces.Add(Namespace);
	}

	// 生成每个命名空间的内容
	for (const FString& Namespace : AllNamespaces)
	{
		FString Content = GenerateNamespaceContent(Namespace, ScriptEngine);
		if (Content.IsEmpty())
			continue;

		// 检查命名空间是否匹配到已导出的类型
		FString* MatchedHeader = TypeNameToHeader.Find(Namespace);
		if (MatchedHeader != nullptr)
		{
			// 匹配成功，追加到该类型所在文件的末尾
			FString& ExistingContent = ContentByHeader.FindOrAdd(*MatchedHeader);
			ExistingContent += Content;
		}
		else
		{
			// 匹配失败，使用虚拟头文件路径单独成文件
			FString VirtualHeader = FString::Printf(TEXT("Namespace/%s.h"), *Namespace);
			FString& ExistingContent = ContentByHeader.FindOrAdd(VirtualHeader);
			ExistingContent += Content;
		}
		Result.ExportedCount++;
	}

	// 写入所有文件
	for (auto& Pair : ContentByHeader)
	{
		// 跳过内容为空或仅包含空白字符的文件
		if (Pair.Value.TrimStartAndEnd().IsEmpty())
			continue;

		FString ExportPath = CalculateExportPath(Pair.Key, ExportBasePath);

		// 确保目录存在
		FString Directory = FPaths::GetPath(ExportPath);
		IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
		if (!PlatformFile.DirectoryExists(*Directory))
		{
			PlatformFile.CreateDirectoryTree(*Directory);
		}

		// 写入文件（UTF-8 无 BOM）
		if (!FFileHelper::SaveStringToFile(Pair.Value, *ExportPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			Result.Errors.Add(FString::Printf(TEXT("Failed to write file: %s"), *ExportPath));
		}
	}

	double EndTime = FPlatformTime::Seconds();
	UE_LOG(LogAngelscriptExporter, Log, TEXT("Symbol export completed in %.3f seconds. Exported: %d, Skipped: %d"),
		(EndTime - StartTime), Result.ExportedCount, Result.SkippedCount);

	return Result;
}

void UAngelscriptSymbolExporter::ExportAngelScriptSymbols(const FString& ExportBasePath)
{
	const FAngelscriptExportResult& AngelscriptExportResult = ExportSymbols(ExportBasePath);

	FString JsonString;
	if (FJsonObjectConverter::UStructToJsonObjectString(FAngelscriptExportResult::StaticStruct(), &AngelscriptExportResult, JsonString, 0, 0))
	{
		UE_LOG(LogAngelscriptExporter, Log, TEXT("Export Result JSON:\n%s"), *JsonString);
	}
	else
	{
		UE_LOG(LogAngelscriptExporter, Error, TEXT("Failed to convert export result to JSON"));
	}
}

/**
 * 获取类型的 C++ 头文件路径
 * 从 UScriptStruct 或 UClass 获取关联的头文件路径
 */
FString UAngelscriptSymbolExporter::GetCppHeaderForType(asITypeInfo* Type)
{
#if WITH_EDITOR
	if (Type == nullptr)
		return FString();

	// 值类型（结构体）
	if ((Type->GetFlags() & asOBJ_VALUE) != 0)
	{
		UScriptStruct* UnrealStruct = (UScriptStruct*)Type->GetUserData();
		if (UnrealStruct != nullptr)
		{
			FString HeaderPath;
			if (FSourceCodeNavigation::FindClassHeaderPath(UnrealStruct, HeaderPath))
			{
				return HeaderPath;
			}
		}
	}

	// 引用类型（类）
	if (Type->GetFlags() & asOBJ_REF)
	{
		UClass* UnrealClass = (UClass*)Type->GetUserData();
		if (UnrealClass != nullptr)
		{
			FString HeaderPath;
			if (FSourceCodeNavigation::FindClassHeaderPath(UnrealClass, HeaderPath))
			{
				return HeaderPath;
			}
		}
	}
#else
	(void)Type;
#endif

	return FString();
}

/**
 * 获取枚举类型的 C++ 头文件路径
 */
FString UAngelscriptSymbolExporter::GetCppHeaderForEnum(asITypeInfo* EnumType)
{
#if WITH_EDITOR
	if (EnumType == nullptr)
		return FString();

	UEnum* UnrealEnum = (UEnum*)EnumType->GetUserData();
	if (UnrealEnum != nullptr)
	{
		FString HeaderPath;
		if (FSourceCodeNavigation::FindClassHeaderPath(UnrealEnum, HeaderPath))
		{
			return HeaderPath;
		}
	}
#else
	(void)EnumType;
#endif

	return FString();
}

/**
 * 根据 C++ 头文件路径计算导出文件路径
 * 转换规则：
 * 1. 将路径分隔符统一为 '/'
 * 2. 去掉 '../' 前缀
 * 3. 将 .h/.hpp 扩展名替换为 .as
 * 4. 拼接到 ExportBasePath/AngelScript/ 目录下
 */
FString UAngelscriptSymbolExporter::CalculateExportPath(const FString& CppHeader, const FString& ExportBasePath)
{
	FString Normalized = CppHeader;

	Normalized.ReplaceInline(TEXT("\\"), TEXT("/"));

	while (Normalized.StartsWith(TEXT("../")))
	{
		Normalized.RemoveAt(0, 3);
	}

	if (Normalized.StartsWith(TEXT("Engine/")))
	{
		// 引擎代码，保持当前逻辑
	}
	else
	{
		int32 SourceIndex = Normalized.Find(TEXT("/Source/"), ESearchCase::IgnoreCase);
		int32 PluginsIndex = Normalized.Find(TEXT("/Plugins/"), ESearchCase::IgnoreCase);

		int32 TargetIndex = INDEX_NONE;
		if (SourceIndex != INDEX_NONE && PluginsIndex != INDEX_NONE)
		{
			TargetIndex = FMath::Min(SourceIndex, PluginsIndex);
		}
		else if (SourceIndex != INDEX_NONE)
		{
			TargetIndex = SourceIndex;
		}
		else if (PluginsIndex != INDEX_NONE)
		{
			TargetIndex = PluginsIndex;
		}

		if (TargetIndex != INDEX_NONE)
		{
			FString BeforeSource = Normalized.Left(TargetIndex);
			int32 LastSlashIndex;
			if (BeforeSource.FindLastChar('/', LastSlashIndex))
			{
				Normalized = Normalized.RightChop(LastSlashIndex + 1);
			}
		}
	}

	if (Normalized.EndsWith(TEXT(".h")))
	{
		Normalized.LeftChopInline(2);
		Normalized += TEXT(".as");
	}
	else if (Normalized.EndsWith(TEXT(".hpp")))
	{
		Normalized.LeftChopInline(4);
		Normalized += TEXT(".as");
	}

	return FPaths::Combine(ExportBasePath, TEXT("AngelScript"), Normalized);
}

bool UAngelscriptSymbolExporter::IsEventType(asITypeInfo* Type)
{
	if (Type == nullptr)
		return false;
	return Type->GetMethodByName("Broadcast") != nullptr;
}

bool UAngelscriptSymbolExporter::IsDelegateType(asITypeInfo* Type)
{
	if (Type == nullptr)
		return false;
	return Type->GetMethodByName("ExecuteIfBound") != nullptr;
}

bool UAngelscriptSymbolExporter::IsEnumType(asITypeInfo* Type)
{
	if (Type == nullptr)
		return false;
	return (Type->GetFlags() & asOBJ_ENUM) != 0;
}

/**
 * 判断是否应该跳过该类型
 * 跳过条件：
 * 1. 类型指针为空
 * 2. 泛型实例（包含 '<' 和 '>'）
 * 3. 以 "__" 开头的内部类型
 */
bool UAngelscriptSymbolExporter::ShouldSkipType(asITypeInfo* Type, const FString& TypeName)
{
	if (Type == nullptr)
		return true;

	// 跳过泛型实例
	if (TypeName.Contains(TEXT("<")) && TypeName.Contains(TEXT(">")))
		return true;

	// 跳过内部类型
	if (TypeName.StartsWith(TEXT("__")))
		return true;

	return false;
}

/**
 * 获取类型声明字符串
 * 根据 TypeId 和 Flags 生成类型声明，包括引用修饰符
 */
FString UAngelscriptSymbolExporter::GetDecl(int TypeId, asIScriptEngine* Engine, asDWORD* Flags)
{
	if (TypeId == -1 || Engine == nullptr)
		return TEXT("?");

	const char* DeclRaw = Engine->GetTypeDeclaration(TypeId);
	FString Decl = ANSI_TO_TCHAR(DeclRaw);

	// 添加引用修饰符
	if (Flags != nullptr)
	{
		if ((*Flags & asTM_CONST) == 0)
		{
			if ((*Flags & asTM_INOUTREF) == asTM_INOUTREF)
				Decl += TEXT("&");
			else if ((*Flags & asTM_INOUTREF) == asTM_OUTREF)
				Decl += TEXT("&out");
			else if ((*Flags & asTM_INOUTREF) == asTM_INREF)
				Decl += TEXT("&in");
		}
	}

	return Decl;
}

/**
 * 格式化方法签名
 * 生成完整的方法签名，包括返回类型、参数列表、const 修饰符
 */
FString UAngelscriptSymbolExporter::FormatMethodSignature(asIScriptFunction* Func, asIScriptEngine* Engine)
{
	if (Func == nullptr || Engine == nullptr)
		return FString();

	FString Result;

	// 返回类型
	asDWORD ReturnFlags;
	FString ReturnType = GetDecl(Func->GetReturnTypeId(&ReturnFlags), Engine, &ReturnFlags);
	Result += ReturnType + TEXT(" ");

	// 方法名
	Result += ANSI_TO_TCHAR(Func->GetName());
	Result += TEXT("(");

	// 参数列表
	int32 ArgCount = Func->GetParamCount();
	int32 HiddenParam = ((asCScriptFunction*)Func)->hiddenArgumentIndex;

	bool bFirst = true;
	for (int32 ArgIndex = 0; ArgIndex < ArgCount; ++ArgIndex)
	{
		// 跳过隐藏参数
		if (ArgIndex == HiddenParam)
			continue;

		const char* ParamNameRaw;
		const char* ParamDefaultRaw;
		asDWORD ParamFlags;
		int ParamType;

		Func->GetParam(ArgIndex, &ParamType, &ParamFlags, &ParamNameRaw, &ParamDefaultRaw);

		// 跳过以 "__" 开头的内部参数
		if (ParamNameRaw != nullptr && ParamNameRaw[0] == '_' && ParamNameRaw[1] == '_')
			continue;

		if (!bFirst)
			Result += TEXT(", ");

		FString Decl = GetDecl(ParamType, Engine, &ParamFlags);

		// 处理 const&in 参数
		asCObjectType* ObjType = ((asCScriptFunction*)Func)->objectType;
		if ((ParamFlags & (asTM_INOUTREF | asTM_CONST)) == (asTM_INREF | asTM_CONST) && ObjType != nullptr && ObjType->templateSubTypes.GetLength() == 0)
			Decl = TEXT("const ") + Decl + TEXT("&in");

		Result += Decl;

		// 参数名
		if (ParamNameRaw != nullptr)
		{
			Result += TEXT(" ");
			Result += ANSI_TO_TCHAR(ParamNameRaw);
		}

		// 默认值
		if (ParamDefaultRaw != nullptr)
		{
			FString ParamDefault = ANSI_TO_TCHAR(ParamDefaultRaw);
			if (ParamDefault.Len() != 0)
			{
				Result += TEXT(" = ");
				Result += ParamDefault;
			}
		}

		bFirst = false;
	}

	Result += TEXT(")");

	// const 修饰符
	if (Func->IsReadOnly())
		Result += TEXT(" const");

	return Result;
}

FString UAngelscriptSymbolExporter::FormatConstructorSignature(asIScriptFunction* Func, asIScriptEngine* Engine, const FString& TypeName)
{
	if (Func == nullptr || Engine == nullptr)
		return FString();

	FString Result;

	Result += TypeName;
	Result += TEXT("(");

	int32 ArgCount = Func->GetParamCount();
	int32 HiddenParam = ((asCScriptFunction*)Func)->hiddenArgumentIndex;

	bool bFirst = true;
	for (int32 ArgIndex = 0; ArgIndex < ArgCount; ++ArgIndex)
	{
		if (ArgIndex == HiddenParam)
			continue;

		const char* ParamNameRaw;
		const char* ParamDefaultRaw;
		asDWORD ParamFlags;
		int ParamType;

		Func->GetParam(ArgIndex, &ParamType, &ParamFlags, &ParamNameRaw, &ParamDefaultRaw);

		if (ParamNameRaw != nullptr && ParamNameRaw[0] == '_' && ParamNameRaw[1] == '_')
			continue;

		if (!bFirst)
			Result += TEXT(", ");

		FString Decl = GetDecl(ParamType, Engine, &ParamFlags);

		asCObjectType* ObjType = ((asCScriptFunction*)Func)->objectType;
		if ((ParamFlags & (asTM_INOUTREF | asTM_CONST)) == (asTM_INREF | asTM_CONST) 
			&& ObjType != nullptr 
			&& ObjType->templateSubTypes.GetLength() == 0)
		{
			Decl = TEXT("const ") + Decl + TEXT("&in");
		}

		Result += Decl;

		if (ParamNameRaw != nullptr)
		{
			Result += TEXT(" ");
			Result += ANSI_TO_TCHAR(ParamNameRaw);
		}

		if (ParamDefaultRaw != nullptr)
		{
			FString ParamDefault = ANSI_TO_TCHAR(ParamDefaultRaw);
			if (ParamDefault.Len() != 0)
			{
				Result += TEXT(" = ");
				Result += ParamDefault;
			}
		}

		bFirst = false;
	}

	Result += TEXT(")");

	return Result;
}

/**
 * 生成类型的 .as 文件内容
 * 生成类或结构体的完整定义，包括文档注释、继承关系、属性、方法
 * 如果类/结构体正文为空（无属性、方法、构造函数），则返回空字符串
 */
FString UAngelscriptSymbolExporter::GenerateTypeContent(asITypeInfo* Type, asIScriptEngine* Engine)
{
	if (Type == nullptr || Engine == nullptr)
		return FString();

	FString TypeName = ANSI_TO_TCHAR(Type->GetName());
	TArray<FString> Lines;

	int32 TypeId = Type->GetTypeId();

	// 类型文档注释
	const FString& TypeDoc = FAngelscriptDocs::GetUnrealDocumentationForType(TypeId);
	if (TypeDoc.Len() != 0)
	{
		TArray<FString> DocLines;
		TypeDoc.ParseIntoArrayLines(DocLines);
		for (const FString& DocLine : DocLines)
		{
			Lines.Add(FString::Printf(TEXT("// %s"), *DocLine));
		}
		Lines.Add(TEXT(""));
	}

	// 判断是结构体还是类
	const bool bIsStruct = (Type->GetFlags() & asOBJ_VALUE) != 0;

	if (bIsStruct)
	{
		Lines.Add(FString::Printf(TEXT("struct %s"), *TypeName));
	}
	else
	{
		// 获取父类名称
		FString SuperName;
		auto ASType = FAngelscriptType::GetByAngelscriptTypeName(TypeName);
		if (ASType.IsValid())
		{
			UClass* ClassPtr = ASType->GetClass(FAngelscriptTypeUsage::DefaultUsage);
			if (ClassPtr != nullptr)
			{
				UClass* SuperPtr = ClassPtr->GetSuperClass();
				if (SuperPtr != nullptr)
				{
					SuperName = FAngelscriptType::GetBoundClassName(SuperPtr);
				}
			}
		}

		if (SuperName.Len() != 0)
			Lines.Add(FString::Printf(TEXT("class %s : %s"), *TypeName, *SuperName));
		else
			Lines.Add(FString::Printf(TEXT("class %s"), *TypeName));
	}

	// 属性列表
	TArray<FString> PropertyLines;
	int32 PropertyCount = Type->GetPropertyCount();
	for (int32 PropIndex = 0; PropIndex < PropertyCount; ++PropIndex)
	{
		const char* Name;
		int PropTypeId;
		int Offset;
		Type->GetProperty(PropIndex, &Name, &PropTypeId, nullptr, nullptr, &Offset);
		asCObjectProperty* ObjProp = ((asCObjectType*)Type)->properties[PropIndex];

		// 跳过已弃用的属性
#if WITH_EDITOR
		if (ObjProp->isDeprecated)
			continue;
#endif

		FString PropName = ANSI_TO_TCHAR(Name);
		FString Decl = GetDecl(PropTypeId, Engine);

		// 访问权限
		FString Access = TEXT("public ");
		if (ObjProp->isProtected)
			Access = TEXT("protected ");
		else if (!ObjProp->Writeable() && !ObjProp->Readable())
		{
			if (ObjProp->Editable())
				Access = TEXT("protected ");
		}

		// 检查属性类型是否是委托类型，添加签名注释
		asITypeInfo* PropTypeInfo = Engine->GetTypeInfoById(PropTypeId);
		if (PropTypeInfo != nullptr)
		{
			FString PropTypeName = ANSI_TO_TCHAR(PropTypeInfo->GetName());
			FString DelegateComment = FormatDelegateSignatureComment(PropTypeName);
			if (!DelegateComment.IsEmpty())
			{
				PropertyLines.Add(FString::Printf(TEXT("    %s"), *DelegateComment));
			}
		}

		// 属性文档注释
		const FString& PropDoc = FAngelscriptDocs::GetUnrealDocumentationForProperty(TypeId, Offset);

		FString PropDecl = FString::Printf(TEXT("    %s%s %s;"), *Access, *Decl, *PropName);

		if (PropDoc.Len() != 0)
		{
			TArray<FString> DocLines;
			PropDoc.ParseIntoArrayLines(DocLines);
			for (const FString& DocLine : DocLines)
			{
				PropertyLines.Add(FString::Printf(TEXT("    // %s"), *DocLine));
			}
		}

		PropertyLines.Add(PropDecl);
	}

	// 构造函数列表（仅结构体）
	TArray<FString> ConstructorLines;
	int32 BehCount = 0;
	if (bIsStruct)
	{
		BehCount = Type->GetBehaviourCount();
		for (int32 BehIndex = 0; BehIndex < BehCount; ++BehIndex)
		{
			asEBehaviours BehType;
			auto* ScriptFunction = (asCScriptFunction*)Type->GetBehaviourByIndex(BehIndex, &BehType);
			if (ScriptFunction == nullptr)
				continue;

			if (ScriptFunction->traits.GetTrait(asTRAIT_DEPRECATED))
				continue;

			if (BehType != asEBehaviours::asBEHAVE_CONSTRUCT)
				continue;

			FString Signature = FormatConstructorSignature(ScriptFunction, Engine, TypeName);
			if (Signature.IsEmpty())
				continue;

			FString Access = TEXT("public ");

			const FString& FuncDoc = FAngelscriptDocs::GetUnrealDocumentation(ScriptFunction->GetId());
			if (FuncDoc.Len() != 0)
			{
				TArray<FString> DocLines;
				FuncDoc.ParseIntoArrayLines(DocLines);
				for (const FString& DocLine : DocLines)
				{
					ConstructorLines.Add(FString::Printf(TEXT("    // %s"), *DocLine));
				}
			}

			ConstructorLines.Add(FString::Printf(TEXT("    %s%s;"), *Access, *Signature));
		}
	}

	// 方法列表
	TArray<FString> MethodLines;
	int32 MethodCount = Type->GetMethodCount();
	for (int32 MethodIndex = 0; MethodIndex < MethodCount; ++MethodIndex)
	{
		auto* ScriptFunction = (asCScriptFunction*)Type->GetMethodByIndex(MethodIndex);
		if (ScriptFunction == nullptr)
			continue;

		// 跳过已弃用的方法
		if (ScriptFunction->traits.GetTrait(asTRAIT_DEPRECATED))
			continue;

		FString MethodName = ANSI_TO_TCHAR(ScriptFunction->GetName());
		if (MethodName.StartsWith(TEXT("__")))
			continue;

		FString Signature = FormatMethodSignature(ScriptFunction, Engine);
		if (Signature.IsEmpty())
			continue;

		// 访问权限
		FString Access = TEXT("public ");
		if (ScriptFunction->IsProtected())
			Access = TEXT("protected ");

		// 方法文档注释
		const FString& FuncDoc = FAngelscriptDocs::GetUnrealDocumentation(ScriptFunction->GetId());
		if (FuncDoc.Len() != 0)
		{
			TArray<FString> DocLines;
			FuncDoc.ParseIntoArrayLines(DocLines);
			for (const FString& DocLine : DocLines)
			{
				MethodLines.Add(FString::Printf(TEXT("    // %s"), *DocLine));
			}
		}

		// 检查方法参数是否是委托类型，添加签名注释
		int32 ArgCount = ScriptFunction->GetParamCount();
		int32 HiddenParam = ((asCScriptFunction*)ScriptFunction)->hiddenArgumentIndex;
		for (int32 ArgIndex = 0; ArgIndex < ArgCount; ++ArgIndex)
		{
			if (ArgIndex == HiddenParam)
				continue;

			const char* ParamNameRaw;
			const char* ParamDefaultRaw;
			asDWORD ParamFlags;
			int ParamType;

			ScriptFunction->GetParam(ArgIndex, &ParamType, &ParamFlags, &ParamNameRaw, &ParamDefaultRaw);

			if (ParamNameRaw != nullptr && ParamNameRaw[0] == '_' && ParamNameRaw[1] == '_')
				continue;

			asITypeInfo* ParamTypeInfo = Engine->GetTypeInfoById(ParamType);
			if (ParamTypeInfo != nullptr)
			{
				FString ParamTypeName = ANSI_TO_TCHAR(ParamTypeInfo->GetName());
				FString DelegateComment = FormatDelegateSignatureComment(ParamTypeName);
				if (!DelegateComment.IsEmpty())
				{
					FString ParamName = ParamNameRaw ? ANSI_TO_TCHAR(ParamNameRaw) : TEXT("");
					MethodLines.Add(FString::Printf(TEXT("    // Param '%s': %s"), *ParamName, *DelegateComment.Mid(3)));
				}
			}
		}

		MethodLines.Add(FString::Printf(TEXT("    %s%s;"), *Access, *Signature));
	}

	// 组装类/结构体正文
	TArray<FString> BodyLines;
	BodyLines.Append(PropertyLines);
	if (bIsStruct)
	{
		BodyLines.Append(ConstructorLines);
		if (BehCount > 0)
			BodyLines.Add(TEXT(""));
	}
	else if (PropertyLines.Num() > 0 && MethodLines.Num() > 0)
	{
		BodyLines.Add(TEXT(""));
	}
	BodyLines.Append(MethodLines);

	// 如果正文为空，则不导出该类型
	if (BodyLines.Num() == 0)
		return FString();

	Lines.Add(TEXT("{"));
	Lines.Append(BodyLines);
	Lines.Add(TEXT("};"));
	Lines.Add(TEXT(""));

	// 组装最终结果
	FString Result;
	for (const FString& Line : Lines)
	{
		Result += Line + LINE_TERMINATOR;
	}

	return Result;
}

void UAngelscriptSymbolExporter::CacheDelegateSignatures(asIScriptEngine* Engine)
{
	if (Engine == nullptr)
		return;

	DelegateSignatureCache.Empty();

	int32 TypeCount = Engine->GetObjectTypeCount();
	for (int32 TypeIndex = 0; TypeIndex < TypeCount; ++TypeIndex)
	{
		asITypeInfo* Type = Engine->GetObjectTypeByIndex(TypeIndex);
		if (Type == nullptr)
			continue;

		FString TypeName = ANSI_TO_TCHAR(Type->GetName());
		if (TypeName.IsEmpty())
			continue;

		bool bIsEvent = IsEventType(Type);
		bool bIsDelegate = IsDelegateType(Type);

		if (!bIsEvent && !bIsDelegate)
			continue;

		asIScriptFunction* SignatureMethod = nullptr;
		if (bIsEvent)
		{
			SignatureMethod = Type->GetMethodByName("Broadcast");
		}
		else if (bIsDelegate)
		{
			SignatureMethod = Type->GetMethodByName("ExecuteIfBound");
		}

		if (SignatureMethod == nullptr)
			continue;

		FDelegateSignature Sig = ExtractDelegateSignature(SignatureMethod, Engine);
		Sig.bIsEvent = bIsEvent;
		Sig.bIsDelegate = bIsDelegate;

		DelegateSignatureCache.Add(TypeName, Sig);
	}
}

FDelegateSignature UAngelscriptSymbolExporter::ExtractDelegateSignature(asIScriptFunction* Func, asIScriptEngine* Engine)
{
	FDelegateSignature Result;

	if (Func == nullptr || Engine == nullptr)
		return Result;

	asDWORD ReturnFlags;
	Result.ReturnType = GetDecl(Func->GetReturnTypeId(&ReturnFlags), Engine, &ReturnFlags);

	int32 ArgCount = Func->GetParamCount();
	int32 HiddenParam = ((asCScriptFunction*)Func)->hiddenArgumentIndex;

	for (int32 ArgIndex = 0; ArgIndex < ArgCount; ++ArgIndex)
	{
		if (ArgIndex == HiddenParam)
			continue;

		const char* ParamNameRaw;
		const char* ParamDefaultRaw;
		asDWORD ParamFlags;
		int ParamType;

		Func->GetParam(ArgIndex, &ParamType, &ParamFlags, &ParamNameRaw, &ParamDefaultRaw);

		if (ParamNameRaw != nullptr && ParamNameRaw[0] == '_' && ParamNameRaw[1] == '_')
			continue;

		FDelegateParamInfo ParamInfo;
		ParamInfo.TypeName = GetDecl(ParamType, Engine, &ParamFlags);

		if (ParamNameRaw != nullptr)
			ParamInfo.Name = ANSI_TO_TCHAR(ParamNameRaw);
		else
			ParamInfo.Name = FString::Printf(TEXT("Param%d"), ArgIndex);

		Result.Params.Add(ParamInfo);
	}

	return Result;
}

FString UAngelscriptSymbolExporter::FormatDelegateSignatureComment(const FString& TypeName)
{
	const FDelegateSignature* Sig = DelegateSignatureCache.Find(TypeName);
	if (Sig == nullptr)
		return FString();

	FString Tag;
	if (Sig->bIsEvent)
		Tag = TEXT("[Event]");
	else if (Sig->bIsDelegate)
		Tag = TEXT("[Delegate]");
	else
		return FString();

	FString Params;
	for (int32 i = 0; i < Sig->Params.Num(); ++i)
	{
		if (i > 0)
			Params += TEXT(", ");
		Params += Sig->Params[i].TypeName;
		if (!Sig->Params[i].Name.IsEmpty())
		{
			Params += TEXT(" ");
			Params += Sig->Params[i].Name;
		}
	}

	return FString::Printf(TEXT("// %s %s(%s)"), *Tag, *Sig->ReturnType, *Params);
}

/**
 * 生成枚举类型的 .as 文件内容
 */
FString UAngelscriptSymbolExporter::GenerateEnumContent(asITypeInfo* EnumType, asIScriptEngine* Engine)
{
	if (EnumType == nullptr || Engine == nullptr)
		return FString();

	FString EnumName = ANSI_TO_TCHAR(EnumType->GetName());
	TArray<FString> Lines;

	int32 TypeId = EnumType->GetTypeId();

	// 枚举文档注释
	const FString& TypeDoc = FAngelscriptDocs::GetUnrealDocumentationForType(TypeId);
	if (TypeDoc.Len() != 0)
	{
		TArray<FString> DocLines;
		TypeDoc.ParseIntoArrayLines(DocLines);
		for (const FString& DocLine : DocLines)
		{
			Lines.Add(FString::Printf(TEXT("// %s"), *DocLine));
		}
		Lines.Add(TEXT(""));
	}

	Lines.Add(FString::Printf(TEXT("enum %s"), *EnumName));
	Lines.Add(TEXT("{"));

	// 枚举值列表
	int32 ValueCount = EnumType->GetEnumValueCount();
	for (int32 i = 0; i < ValueCount; ++i)
	{
		int32 Value;
		const char* ValueName = EnumType->GetEnumValueByIndex(i, &Value);
		FString ValueNameStr = ANSI_TO_TCHAR(ValueName);

		// 枚举值文档注释
		FString Doc;
#if WITH_EDITOR
		UEnum* UnrealEnum = (UEnum*)EnumType->GetUserData();
		if (UnrealEnum != nullptr)
		{
			int32 ValueIndex = UnrealEnum->GetIndexByValue(Value);
			Doc = UnrealEnum->GetMetaData(TEXT("ToolTip"), ValueIndex);
		}
#endif

		if (Doc.Len() != 0)
		{
			TArray<FString> DocLines;
			Doc.ParseIntoArrayLines(DocLines);
			for (const FString& DocLine : DocLines)
			{
				Lines.Add(FString::Printf(TEXT("    // %s"), *DocLine));
			}
		}

		// 最后一个枚举值不加逗号
		bool bIsLast = (i == ValueCount - 1);
		if (bIsLast)
			Lines.Add(FString::Printf(TEXT("    %s"), *ValueNameStr));
		else
			Lines.Add(FString::Printf(TEXT("    %s,"), *ValueNameStr));
	}

	Lines.Add(TEXT("};"));
	Lines.Add(TEXT(""));

	// 组装最终结果
	FString Result;
	for (const FString& Line : Lines)
	{
		Result += Line + LINE_TERMINATOR;
	}

	return Result;
}

/**
 * 生成命名空间的 .as 文件内容（全局函数）
 * 如果命名空间只包含 StaticClass()，则返回空字符串
 */
FString UAngelscriptSymbolExporter::GenerateNamespaceContent(const FString& Namespace, asIScriptEngine* Engine)
{
	if (Engine == nullptr)
		return FString();

	asCScriptEngine* ScriptEngine = (asCScriptEngine*)Engine;

	// 收集命名空间正文
	TArray<FString> BodyLines;
	bool bHasGlobalVars = false;
	bool bHasNonStaticClassFunc = false;

	int32 GlobalVarCount = ScriptEngine->registeredGlobalProps.GetLength();
	for (int32 VarIndex = 0; VarIndex < GlobalVarCount; ++VarIndex)
	{
		asCGlobalProperty* GlobalProp = ScriptEngine->registeredGlobalProps[VarIndex];
		if (GlobalProp == nullptr)
			continue;

		FString VarNamespace = ANSI_TO_TCHAR(GlobalProp->nameSpace->GetName());
		if (VarNamespace != Namespace)
			continue;

		FString VarName = ANSI_TO_TCHAR(GlobalProp->name.AddressOf());
		if (VarName.IsEmpty() || VarName[0] == '_')
			continue;

		FString Decl = GetDecl(ScriptEngine->GetTypeIdFromDataType(GlobalProp->type), Engine);
		if (Decl.IsEmpty())
			continue;

		const FString& VarDoc = FAngelscriptDocs::GetDocumentationForGlobalVariable(GlobalProp->id);
		if (VarDoc.Len() != 0)
		{
			TArray<FString> DocLines;
			VarDoc.ParseIntoArrayLines(DocLines);
			for (const FString& DocLine : DocLines)
			{
				if (Namespace.Len() != 0)
					BodyLines.Add(FString::Printf(TEXT("    // %s"), *DocLine));
				else
					BodyLines.Add(FString::Printf(TEXT("// %s"), *DocLine));
			}
		}

		FString VarDecl;
		if (GlobalProp->type.IsReadOnly())
			VarDecl = FString::Printf(TEXT("const %s %s"), *Decl, *VarName);
		else
			VarDecl = FString::Printf(TEXT("%s %s"), *Decl, *VarName);

		if (Namespace.Len() != 0)
			BodyLines.Add(FString::Printf(TEXT("    %s;"), *VarDecl));
		else
			BodyLines.Add(FString::Printf(TEXT("%s;"), *VarDecl));

		bHasGlobalVars = true;
	}

	int32 GlobalFuncCount = Engine->GetGlobalFunctionCount();
	for (int32 FuncIndex = 0; FuncIndex < GlobalFuncCount; ++FuncIndex)
	{
		auto* Func = Engine->GetGlobalFunctionByIndex(FuncIndex);
		FString FuncNamespace = ANSI_TO_TCHAR(Func->GetNamespace());

		// 只处理当前命名空间的函数
		if (FuncNamespace != Namespace)
			continue;

		FString FuncName = ANSI_TO_TCHAR(Func->GetName());
		if (FuncName.StartsWith(TEXT("__")))
			continue;

		// 跳过已弃用的函数
		if (((asCScriptFunction*)Func)->traits.GetTrait(asTRAIT_DEPRECATED))
			continue;

		FString Signature = FormatMethodSignature(Func, Engine);
		if (Signature.IsEmpty())
			continue;

		// 函数文档注释
		const FString& FuncDoc = FAngelscriptDocs::GetUnrealDocumentation(Func->GetId());
		if (FuncDoc.Len() != 0)
		{
			TArray<FString> DocLines;
			FuncDoc.ParseIntoArrayLines(DocLines);
			for (const FString& DocLine : DocLines)
			{
				if (Namespace.Len() != 0)
					BodyLines.Add(FString::Printf(TEXT("    // %s"), *DocLine));
				else
					BodyLines.Add(FString::Printf(TEXT("// %s"), *DocLine));
			}
		}

		// 函数声明
		if (Namespace.Len() != 0)
			BodyLines.Add(FString::Printf(TEXT("    %s;"), *Signature));
		else
			BodyLines.Add(FString::Printf(TEXT("%s;"), *Signature));

		if (FuncName != TEXT("StaticClass"))
			bHasNonStaticClassFunc = true;
	}

	// 如果命名空间为空或只包含 StaticClass()，则不导出
	if (!bHasGlobalVars && !bHasNonStaticClassFunc)
		return FString();

	// 组装最终结果
	TArray<FString> Lines;
	if (Namespace.Len() != 0)
	{
		Lines.Add(FString::Printf(TEXT("namespace %s"), *Namespace));
		Lines.Add(TEXT("{"));
	}

	Lines.Append(BodyLines);

	// 命名空间结束
	if (Namespace.Len() != 0)
	{
		Lines.Add(TEXT("}"));
	}

	Lines.Add(TEXT(""));

	FString Result;
	for (const FString& Line : Lines)
	{
		Result += Line + LINE_TERMINATOR;
	}

	return Result;
}