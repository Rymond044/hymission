
#include <bits/stdc++.h>
// Read private declarations only in this offline type check. Production uses
// function hooks, and never accesses these renderer members directly.
#define private public
#define protected public
#include "overview_controller.hpp"
#include <hyprland/src/desktop/view/window/Window.hpp>
#include <hyprland/src/desktop/view/window/WindowPresentation.hpp>
#include <hyprland/src/desktop/state/FocusState.hpp>
#include <hyprland/src/desktop/state/ViewHitTester.hpp>
#include <hyprland/src/layout/algorithm/tiled/scrolling/ScrollingAlgorithm.hpp>
#include <hyprland/src/layout/supplementary/DragController.hpp>
#include <hyprland/src/managers/input/UnifiedWorkspaceSwipeGesture.hpp>
#include <hyprland/src/managers/input/trackpad/gestures/WorkspaceSwipeGesture.hpp>
#include <hyprland/src/managers/input/trackpad/gestures/ScrollMoveGesture.hpp>
#include <hyprland/src/animation/WorkspaceAnimationController.hpp>
#include <hyprland/src/render/GLRenderer.hpp>
#include <hyprland/src/render/ElementRenderer.hpp>
#include <hyprland/src/render/decorations/CHyprBorderDecoration.hpp>
#include <hyprland/src/render/decorations/CHyprDropShadowDecoration.hpp>
#include <hyprland/src/render/decorations/CHyprGroupBarDecoration.hpp>
#undef protected
#undef private
using namespace hymission;
template<class Fn, class Class> struct Member;
template<class R, class This, class... Args, class Class>
struct Member<R (*)(This, Args...), Class> {
    using Type = std::conditional_t<std::is_const_v<std::remove_pointer_t<This>>,
        R (Class::*)(Args...) const, R (Class::*)(Args...)>;
    static_assert(std::is_convertible_v<std::conditional_t<std::is_const_v<std::remove_pointer_t<This>>, const Class*, Class*>, This>);
};
namespace Overview {
using SurfaceGetTexBoxFn = CBox (*)(void*);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceGetTexBoxFn, CSurfacePassElement>::Type>(&CSurfacePassElement::getTexBox))>);
using SurfaceBoundingBoxFn = std::optional<CBox> (*)(void*, Render::CRenderContext&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceBoundingBoxFn, CSurfacePassElement>::Type>(&CSurfacePassElement::boundingBox))>);
using SurfaceOpaqueRegionFn = CRegion (*)(void*, Render::CRenderContext&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceOpaqueRegionFn, CSurfacePassElement>::Type>(&CSurfacePassElement::opaqueRegion))>);
using SurfaceVisibleRegionFn = CRegion (*)(void*, Render::CRenderContext&, bool&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceVisibleRegionFn, CSurfacePassElement>::Type>(&CSurfacePassElement::visibleRegion))>);
using SurfaceDrawFn = std::vector<UP<IPassElement>> (*)(void*, Render::CRenderContext&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceDrawFn, IPassElement>::Type>(&IPassElement::draw))>);
using SurfaceBlurNeedsFn = bool (*)(void*, Render::CRenderContext&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceBlurNeedsFn, CSurfacePassElement>::Type>(&CSurfacePassElement::needsLiveBlur))>);
using ShouldRenderWindowFn = bool (*)(void*, PHLWINDOW, PHLMONITOR);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<ShouldRenderWindowFn, Render::IHyprRenderer>::Type>(&Render::IHyprRenderer::shouldRenderWindow))>);
using EffectiveAlphaFn = Render::SWindowRenderPresentation (*)(const Desktop::View::CWindowPresentation*, Render::eSceneMode);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<EffectiveAlphaFn, Desktop::View::CWindowPresentation>::Type>(&Desktop::View::CWindowPresentation::renderPresentation))>);
using RendererDrawElementFn = void (*)(void*, Render::CRenderContext&, WP<IPassElement>, const CRegion&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<RendererDrawElementFn, Render::IHyprRenderer>::Type>(&Render::IHyprRenderer::draw))>);
using RenderLayerFn = void (*)(void*, Render::CRenderContext&, PHLLS, PHLMONITOR, const Time::steady_tp&, bool, bool, bool);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<RenderLayerFn, Render::IHyprRenderer>::Type>(&Render::IHyprRenderer::renderLayer))>);
using CustomShadowFn = void (*)(void*, Render::CRenderContext&, const CBox&, int, float, int, const Config::CGradientValueData&, float, const Render::SWindowRenderPresentation&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<CustomShadowFn, Render::GL::CHyprGLRenderer>::Type>(&Render::GL::CHyprGLRenderer::drawShadow))>);
using BorderDrawFn = void (*)(void*, Render::CRenderContext&, PHLMONITOR, const float&, const Render::SWindowRenderPresentation&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<BorderDrawFn, CHyprBorderDecoration>::Type>(&CHyprBorderDecoration::draw))>);
using CalculateUVForSurfaceFn = void (*)(void*, Render::CRenderContext&, PHLWINDOW, SP<CWLSurfaceResource>, PHLMONITOR, bool, const Vector2D&, const Vector2D&, bool);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<CalculateUVForSurfaceFn, Render::IElementRenderer>::Type>(&Render::IElementRenderer::calculateUVForSurface))>);
using WorkspaceSwipeBeginFn = void (*)(void*, const ITrackpadGesture::STrackpadGestureBegin&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<WorkspaceSwipeBeginFn, CWorkspaceSwipeGesture>::Type>(&CWorkspaceSwipeGesture::begin))>);
using WorkspaceSwipeUpdateFn = void (*)(void*, const ITrackpadGesture::STrackpadGestureUpdate&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<WorkspaceSwipeUpdateFn, CWorkspaceSwipeGesture>::Type>(&CWorkspaceSwipeGesture::update))>);
using WorkspaceSwipeEndFn = void (*)(void*, const ITrackpadGesture::STrackpadGestureEnd&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<WorkspaceSwipeEndFn, CWorkspaceSwipeGesture>::Type>(&CWorkspaceSwipeGesture::end))>);
using UnifiedWorkspaceSwipeBeginFn = bool (*)(void*, PHLMONITOR);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<UnifiedWorkspaceSwipeBeginFn, CUnifiedWorkspaceSwipeGesture>::Type>(&CUnifiedWorkspaceSwipeGesture::begin))>);
using UnifiedWorkspaceSwipeUpdateFn = void (*)(void*, double);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<UnifiedWorkspaceSwipeUpdateFn, CUnifiedWorkspaceSwipeGesture>::Type>(&CUnifiedWorkspaceSwipeGesture::update))>);
using UnifiedWorkspaceSwipeEndFn = void (*)(void*);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<UnifiedWorkspaceSwipeEndFn, CUnifiedWorkspaceSwipeGesture>::Type>(&CUnifiedWorkspaceSwipeGesture::end))>);
using ScrollMoveGestureBeginFn = void (*)(void*, const ITrackpadGesture::STrackpadGestureBegin&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<ScrollMoveGestureBeginFn, CScrollMoveTrackpadGesture>::Type>(&CScrollMoveTrackpadGesture::begin))>);
using ScrollMoveGestureUpdateFn = void (*)(void*, const ITrackpadGesture::STrackpadGestureUpdate&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<ScrollMoveGestureUpdateFn, CScrollMoveTrackpadGesture>::Type>(&CScrollMoveTrackpadGesture::update))>);
using ScrollMoveGestureEndFn = void (*)(void*, const ITrackpadGesture::STrackpadGestureEnd&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<ScrollMoveGestureEndFn, CScrollMoveTrackpadGesture>::Type>(&CScrollMoveTrackpadGesture::end))>);
}
namespace Stage {
using RecheckFn = void (*)(Layout::CSpace*);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<RecheckFn, Layout::CSpace>::Type>(&Layout::CSpace::recheckWorkArea))>);
using DragEndFn = bool (*)(Layout::Supplementary::CDragStateController*);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<DragEndFn, Layout::Supplementary::CDragStateController>::Type>(&Layout::Supplementary::CDragStateController::dragEnd))>);
using WindowFocusFn = void (*)(Desktop::CFocusState*, PHLWINDOW, Desktop::eFocusReason, SP<CWLSurfaceResource>);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<WindowFocusFn, Desktop::CFocusState>::Type>(&Desktop::CFocusState::rawWindowFocus))>);
using ScrollFocusFn = void (*)(Layout::Tiled::CScrollingAlgorithm*, SP<Layout::ITarget>, Layout::Tiled::CScrollingAlgorithm::eInputMode);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<ScrollFocusFn, Layout::Tiled::CScrollingAlgorithm>::Type>(&Layout::Tiled::CScrollingAlgorithm::focusOnInput))>);
using WindowAtFn = PHLWINDOW (*)(const Desktop::CViewHitTester*, const Vector2D&, uint16_t, PHLWINDOW);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<WindowAtFn, Desktop::CViewHitTester>::Type>(&Desktop::CViewHitTester::windowAt))>);
using RoundingFn = float (*)(Desktop::View::CWindowPresentation*);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<RoundingFn, Desktop::View::CWindowPresentation>::Type>(&Desktop::View::CWindowPresentation::rounding))>);
using RenderWindowFn = void (*)(Render::IHyprRenderer*, Render::CRenderContext&, PHLWINDOW, PHLMONITOR, const Render::SWindowRenderPresentation&, const Time::steady_tp&, bool, Render::eRenderPassMode, bool, bool);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<RenderWindowFn, Render::IHyprRenderer>::Type>(&Render::IHyprRenderer::renderWindow))>);
using ShouldBlurFn = bool (*)(const Desktop::View::CWindow*, const Render::SWindowRenderPresentation&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<ShouldBlurFn, Desktop::View::CWindow>::Type>(&Desktop::View::CWindow::shouldBlur))>);
using SurfaceBoxFn = CBox (*)(CSurfacePassElement*);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceBoxFn, CSurfacePassElement>::Type>(&CSurfacePassElement::getTexBox))>);
using SurfaceVisibleFn = CRegion (*)(CSurfacePassElement*, Render::CRenderContext&, bool&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceVisibleFn, CSurfacePassElement>::Type>(&CSurfacePassElement::visibleRegion))>);
using SurfaceUVFn = void (*)(void*, Render::CRenderContext&, PHLWINDOW, SP<CWLSurfaceResource>, PHLMONITOR, bool, const Vector2D&, const Vector2D&, bool);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SurfaceUVFn, Render::IElementRenderer>::Type>(&Render::IElementRenderer::calculateUVForSurface))>);
using ChangeWorkspaceFn = void (*)(Monitor::CMonitor*, const PHLWORKSPACE&, bool, bool, bool);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<ChangeWorkspaceFn, Monitor::CMonitor>::Type>(&Monitor::CMonitor::changeWorkspace))>);
using SwipeBeginFn = bool (*)(CUnifiedWorkspaceSwipeGesture*, PHLMONITOR);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SwipeBeginFn, CUnifiedWorkspaceSwipeGesture>::Type>(&CUnifiedWorkspaceSwipeGesture::begin))>);
using SwipeUpdateFn = void (*)(CUnifiedWorkspaceSwipeGesture*, double);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SwipeUpdateFn, CUnifiedWorkspaceSwipeGesture>::Type>(&CUnifiedWorkspaceSwipeGesture::update))>);
using SwipeEndFn = void (*)(CUnifiedWorkspaceSwipeGesture*);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<SwipeEndFn, CUnifiedWorkspaceSwipeGesture>::Type>(&CUnifiedWorkspaceSwipeGesture::end))>);
using BlurFramebufferFn = SP<Render::IFramebuffer> (*)(Render::IHyprRenderer*, Render::CRenderContext&, float, const CRegion&, const Render::SBlurContext&);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<BlurFramebufferFn, Render::IHyprRenderer>::Type>(&Render::IHyprRenderer::blurMainFramebuffer))>);
using FadeoutsFn = void (*)(Render::IHyprRenderer*, Render::CRenderContext&, PHLMONITOR, Desktop::eFadeoutPlane, PHLWORKSPACE);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<FadeoutsFn, Render::IHyprRenderer>::Type>(&Render::IHyprRenderer::renderFadeouts))>);
}
using AddPassFn = void (*)(Render::CRenderContext&, UP<IPassElement>&&);
static_assert(std::is_same_v<AddPassFn, decltype(&Render::IHyprRenderer::addPassElement)>);
using WorkspaceAnimationFn = void (*)(PHLWORKSPACE, Animation::Workspace::eAnimationType, bool, bool, std::optional<std::string>);
static_assert(std::is_same_v<WorkspaceAnimationFn, decltype(&Animation::Workspace::startAnimation)>);
static_assert(std::is_same_v<Overview::BorderDrawFn, void (*)(void*, Render::CRenderContext&, PHLMONITOR, const float&, const Render::SWindowRenderPresentation&)>);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<Overview::BorderDrawFn, CHyprDropShadowDecoration>::Type>(&CHyprDropShadowDecoration::draw))>);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<Overview::BorderDrawFn, CHyprGroupBarDecoration>::Type>(&CHyprGroupBarDecoration::draw))>);
static_assert(std::is_member_function_pointer_v<decltype(static_cast<Member<Overview::SurfaceBlurNeedsFn, CSurfacePassElement>::Type>(&CSurfacePassElement::needsPrecomputeBlur))>);
using ActionFullscreenFn = Config::Actions::ActionResult (*)(Fullscreen::eFullscreenMode, bool, std::optional<PHLWINDOW>);
static_assert(std::is_same_v<ActionFullscreenFn, decltype(static_cast<ActionFullscreenFn>(&Config::Actions::fullscreenWindow))>);
using ActionFullscreenStateFn = Config::Actions::ActionResult (*)(Fullscreen::eFullscreenMode, Fullscreen::eFullscreenMode, bool, std::optional<PHLWINDOW>);
static_assert(std::is_same_v<ActionFullscreenStateFn, decltype(static_cast<ActionFullscreenStateFn>(&Config::Actions::fullscreenWindow))>);
using ActionWorkspaceFn = Config::Actions::ActionResult (*)(const std::string&);
static_assert(std::is_same_v<ActionWorkspaceFn, decltype(static_cast<ActionWorkspaceFn>(&Config::Actions::changeWorkspace))>);
static_assert(std::is_same_v<ActionWorkspaceFn, decltype(static_cast<ActionWorkspaceFn>(&Config::Actions::changeWorkspaceOnCurrentMonitor))>);
using GradientFn = CAnimatedDecorationGradient::SRenderState (CAnimatedDecorationGradient::*)() const;
static_assert(std::is_same_v<GradientFn, decltype(&CAnimatedDecorationGradient::renderState)>);
