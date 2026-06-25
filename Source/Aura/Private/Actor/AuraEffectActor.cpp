// Fill out your copyright notice in the Description page of Project Settings.


#include "Actor/AuraEffectActor.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "Components/SphereComponent.h"
#include "AbilitySystemInterface.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"

AAuraEffectActor::AAuraEffectActor()
{

	PrimaryActorTick.bCanEverTick = false;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>("SecneRoot"));


}




void AAuraEffectActor::BeginPlay()
{
	Super::BeginPlay();
	
}



/**
 * 对目标角色应用一个 Gameplay Effect（游戏效果）
 *
 * 这个函数的作用是：让目标角色的 AbilitySystemComponent 接收一个 GE，
 * GE 会修改目标角色的属性（比如扣血、加蓝、上Buff等）
 *
 * @param target              目标角色（必须是实现了 IAbilitySystemInterface 接口的 Actor）
 * @param GameplayEffectClass 要应用的 GE 类型（在蓝图中创建的 GE 类）
 */
void AAuraEffectActor::ApplyEffectToActor(AActor* TargetActor, TSubclassOf<UGameplayEffect> GameplayEffectClass)
{
    // 1. 获取目标的 ASC（Ability System Component）
    //    每个使用 GAS 的角色身上都有一个 ASC，负责管理所有属性和效果
    UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
    if (TargetASC == nullptr) return; // 目标没有 ASC → 无法应用效果，直接返回

    // 2. 安全检查：确保传入的 GE 类是有效的
    //    check() 在 Shipping 构建中会被移除，在开发构建中如果失败会触发断点
    check(GameplayEffectClass);

    // 3. 创建效果上下文（Effect Context）
    //    上下文记录了"这个效果是谁施加的"等额外信息
    //    比如：伤害来源是玩家还是怪物，方便后续计算
    FGameplayEffectContextHandle EffectContextHandle = TargetASC->MakeEffectContext();
    EffectContextHandle.AddSourceObject(this); // 记录施法者（当前这个药水/陷阱 Actor）

    // 4. 创建效果规格（Effect Spec）
    //    规格包含了：用哪个 GE、等级是多少、上下文是什么
    //    相当于一个"效果配方"，还没真正执行
    const FGameplayEffectSpecHandle EffectSpecHandle = TargetASC->MakeOutgoingSpec(
        GameplayEffectClass, // 要应用的 GE 类
        1.f,                 // 效果等级（会影响 GE 中配置的数值，比如 1 级加 10 血，2 级加 20 血）
        EffectContextHandle  // 上下文信息
    );

    // 5. 正式应用效果到目标身上
    //    此时 GE 中的 Modifier 会生效，修改目标属性，触发各种回调
    //    Data.Get() 获取 EffectSpec 的原始指针
    FActiveGameplayEffectHandle ActiveEffectHandle = TargetASC->ApplyGameplayEffectSpecToSelf(*EffectSpecHandle.Data.Get());



    const bool bIsInfinite = EffectSpecHandle.Data.Get()->Def.Get()->DurationPolicy == EGameplayEffectDurationType::Infinite;
    if (bIsInfinite && InfiniteEffectRemovalPolicy == EEffectRemovalPolicy::RemoveOnEndOverlap)
    {
        ActiveEffectHandles.Add(ActiveEffectHandle, TargetASC);
    }


}


void AAuraEffectActor::OnOverlap(AActor* TargetActor)
{
    if (InstantEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnOverlap)
    {
        ApplyEffectToActor(TargetActor, InstantGameplayEffectClass);
    }
    if (DurationEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnOverlap)
    {
        ApplyEffectToActor(TargetActor, DurationGameplayEffectClass);
    }
    if (InfiniteEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnOverlap)
    {
        ApplyEffectToActor(TargetActor, InfiniteGameplayEffectClass);
    }
}

void AAuraEffectActor::OnEndOverlap(AActor* TargetActor)
{
    if (InstantEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
    {
        ApplyEffectToActor(TargetActor, InstantGameplayEffectClass);
    }
    if (DurationEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
    {
        ApplyEffectToActor(TargetActor, DurationGameplayEffectClass);
    }
    if (InfiniteEffectApplicationPolicy == EEffectApplicationPolicy::ApplyOnEndOverlap)
    {
        ApplyEffectToActor(TargetActor, InfiniteGameplayEffectClass);
    }
    if (InfiniteEffectRemovalPolicy == EEffectRemovalPolicy::RemoveOnEndOverlap)
    {
        UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
        if (!IsValid(TargetASC))return;

        TArray<FActiveGameplayEffectHandle>HandlesToRemove;

        for (auto HandlePair : ActiveEffectHandles) {
            if (HandlePair.Value == TargetASC) {
                TargetASC->RemoveActiveGameplayEffect(HandlePair.Key,1);
                HandlesToRemove.Add(HandlePair.Key);
            }
        }
        for (FActiveGameplayEffectHandle& Handle : HandlesToRemove) {
            ActiveEffectHandles.FindAndRemoveChecked(Handle);
        }
    }
}