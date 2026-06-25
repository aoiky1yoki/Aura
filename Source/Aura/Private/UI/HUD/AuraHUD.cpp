// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/HUD/AuraHUD.h"

#include "UI/Widget/AuraUserWidget.h"
#include "UI/WidgetController/OverlayWidgetController.h"

UOverlayWidgetController* AAuraHUD::GetOverlayWidgetController(const FWidgetControllerParams& WCParams)
{
	// 如果控制器未创建，则新建一个
	if (OverlayWidgetController == nullptr) {
		OverlayWidgetController = NewObject<UOverlayWidgetController>(this, OverlayWidgetControllerClass);
		OverlayWidgetController->SetWidgetControllerParams(WCParams);
		OverlayWidgetController->BindCallbacksToDependencies();

		return OverlayWidgetController;
	}

	return OverlayWidgetController;
}

void AAuraHUD::InitOverlay(APlayerController* PC, APlayerState* PS, UAbilitySystemComponent* ASC, UAttributeSet* AS)
{
	// 检查蓝图类是否已在BP_AuraHUD中配置
	checkf(OverlayWidgetClass, TEXT("Overlay Widget Class未初始化，前往BP_AuraHUD进行初始化！"));
	checkf(OverlayWidgetControllerClass, TEXT("Overlay Widget Controller Class未初始化，前往BP_AuraHUD进行初始化！"));

	// 创建Widget并转为AuraUserWidget类型
	UUserWidget* Widget = CreateWidget<UUserWidget>(GetWorld(), OverlayWidgetClass);
	OverlayWidget = Cast<UAuraUserWidget>(Widget);

	// 构造参数并获取/创建Controller
	const FWidgetControllerParams WCParams(PC, PS, ASC, AS);
	UOverlayWidgetController* WidgetController = GetOverlayWidgetController(WCParams);


	// 将Controller绑定到Widget，并添加到视口
	OverlayWidget->SetWidgetController(WidgetController);

	WidgetController->BroadcastInitialValues();

	Widget->AddToViewport();

}