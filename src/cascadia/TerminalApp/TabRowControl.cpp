// Copyright (c) Microsoft Corporation.
// Licensed under the MIT license.

#include "pch.h"
#include "TabRowControl.h"

#include "TabRowControl.g.cpp"

using namespace winrt::Windows::ApplicationModel::DataTransfer;

using namespace winrt;
using namespace winrt::Microsoft::UI::Xaml;
using namespace winrt::Windows::UI::Text;

namespace winrt
{
    namespace MUX = Microsoft::UI::Xaml;
    namespace WUX = Windows::UI::Xaml;
}

namespace winrt::TerminalApp::implementation
{
    TabRowControl::TabRowControl()
    {
        InitializeComponent();
    }

    void TabRowControl::OnNewTabPointerEntered(const Windows::Foundation::IInspectable&, const WUX::Input::PointerRoutedEventArgs&)
    {
        _updateNewTabGlyph();

        // The host intercepts Alt key-up before XAML sees it (GH#6421).
        // Sample the modifier while hovering so the terminal can keep keyboard focus.
        if (!_newTabHoverTimer)
        {
            _newTabHoverTimer.Interval(std::chrono::milliseconds{ 50 });
            _newTabHoverTimer.Tick([weakThis = get_weak()](auto&&, auto&&) {
                if (const auto self = weakThis.get())
                {
                    self->_updateNewTabGlyph();
                }
            });
        }
        _newTabHoverTimer.Start();
    }

    void TabRowControl::OnNewTabPointerExited(const Windows::Foundation::IInspectable&, const WUX::RoutedEventArgs&)
    {
        _newTabHoverTimer.Stop();
        NewTabGlyph().Glyph(L"\uE710"); // Add
    }

    void TabRowControl::_updateNewTabGlyph()
    {
        const bool altOnly = ::GetAsyncKeyState(VK_MENU) < 0 &&
                             ::GetAsyncKeyState(VK_SHIFT) >= 0 &&
                             ::GetAsyncKeyState(VK_CONTROL) >= 0;
        const auto glyph = altOnly ? L"\uF246" : L"\uE710"; // Split panes or Add
        const auto icon = NewTabGlyph();
        if (icon.Glyph() != glyph)
        {
            icon.Glyph(glyph);
        }
    }

    // Method Description:
    // - Bound in the Xaml editor to the [+] button.
    // Arguments:
    // <unused>
    void TabRowControl::OnNewTabButtonClick(const IInspectable&, const Controls::SplitButtonClickEventArgs&)
    {
    }

    // Method Description:
    // - Bound in Drag&Drop of the Xaml editor to the [+] button.
    // Arguments:
    // <unused>
    void TabRowControl::OnNewTabButtonDrop(const IInspectable&, const winrt::Windows::UI::Xaml::DragEventArgs&)
    {
    }

    // Method Description:
    // - Bound in Drag-over of the Xaml editor to the [+] button.
    // Allows drop of 'StorageItems' which will be used as StartingDirectory
    // Arguments:
    //  - <unused>
    //  - e: DragEventArgs which hold the items
    void TabRowControl::OnNewTabButtonDragOver(const IInspectable&, const winrt::Windows::UI::Xaml::DragEventArgs& e)
    {
        // We can only handle drag/dropping StorageItems (files).
        // If the format on the clipboard is anything else, returning
        // early here will prevent the drag/drop from doing anything.
        if (!e.DataView().Contains(StandardDataFormats::StorageItems()))
        {
            return;
        }

        // Make sure to set the AcceptedOperation, so that we can later receive the path in the Drop event
        e.AcceptedOperation(DataPackageOperation::Copy);

        const auto modifiers = static_cast<uint32_t>(e.Modifiers());
        if (WI_IsFlagSet(modifiers, static_cast<uint32_t>(DragDrop::DragDropModifiers::Alt)))
        {
            e.DragUIOverride().Caption(RS_(L"DropPathTabSplit/Text"));
        }
        else if (WI_IsFlagSet(modifiers, static_cast<uint32_t>(DragDrop::DragDropModifiers::Shift)))
        {
            e.DragUIOverride().Caption(RS_(L"DropPathTabNewWindow/Text"));
        }
        else
        {
            e.DragUIOverride().Caption(RS_(L"DropPathTabRun/Text"));
        }

        // Sets if the caption is visible
        e.DragUIOverride().IsCaptionVisible(true);
        // Sets if the dragged content is visible
        e.DragUIOverride().IsContentVisible(false);
        // Sets if the glyph is visible
        e.DragUIOverride().IsGlyphVisible(false);
    }
}
