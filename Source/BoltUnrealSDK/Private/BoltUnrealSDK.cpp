#include "BoltUnrealSDK.h"
#include "Components/WebBrowser.h"
#include "Engine/Engine.h"

void UBoltUnrealSDK::OpenWebView(const FString& URL)
{
    const bool bIsHttps = URL.StartsWith(TEXT("https://"), ESearchCase::IgnoreCase);
    const bool bIsLocalHttp = URL.StartsWith(TEXT("http://localhost"), ESearchCase::IgnoreCase)
        || URL.StartsWith(TEXT("http://127.0.0.1"), ESearchCase::IgnoreCase);

    if (!bIsHttps && !bIsLocalHttp)
    {
        UE_LOG(LogTemp, Error, TEXT("Bolt SDK blocked an unsupported WebView URL scheme."));
        return;
    }

    if (!GEngine || !GEngine->GameViewport)
    {
        UE_LOG(LogTemp, Error, TEXT("Bolt SDK cannot open WebView: game viewport is unavailable."));
        return;
    }

    // README instructs developers to create this widget under /Game/UI/.
    UClass* WebWidgetClass = LoadClass<UUserWidget>(
        nullptr, TEXT("/Game/UI/WebViewWidget.WebViewWidget_C"));

    if (!WebWidgetClass)
    {
        UE_LOG(LogTemp, Error, TEXT("Bolt SDK WebView widget not found at /Game/UI/WebViewWidget."));
        return;
    }

    UUserWidget* WebWidget = CreateWidget<UUserWidget>(GEngine->GameViewport, WebWidgetClass);
    if (!WebWidget)
    {
        UE_LOG(LogTemp, Error, TEXT("Bolt SDK failed to create the WebView widget."));
        return;
    }

    UWebBrowser* WebBrowser = Cast<UWebBrowser>(
        WebWidget->GetWidgetFromName(TEXT("WebBrowser")));

    if (!WebBrowser)
    {
        UE_LOG(LogTemp, Error, TEXT("Bolt SDK widget must contain a Web Browser named WebBrowser."));
        return;
    }

    WebWidget->AddToViewport();
    WebBrowser->LoadURL(URL);
}

void UBoltUnrealSDK::SendAPIRequest(const FString& Endpoint, const FString& Verb, const FString& Content)
{
    TSharedRef<IHttpRequest> Request = FHttpModule::Get().CreateRequest();
    Request->SetURL(Endpoint);
    Request->SetVerb(Verb);
    Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
    Request->SetContentAsString(Content);
    Request->OnProcessRequestComplete().BindUObject(this, &UBoltUnrealSDK::OnAPIResponseReceived);
    Request->ProcessRequest();
}

void UBoltUnrealSDK::OnAPIResponseReceived(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
    if (bWasSuccessful && Response.IsValid())
    {
        FString ResponseString = Response->GetContentAsString();
        UE_LOG(LogTemp, Log, TEXT("Bolt SDK Response: %s"), *ResponseString);
    }
    else
    {
        UE_LOG(LogTemp, Error, TEXT("Bolt SDK API call failed."));
    }
}
