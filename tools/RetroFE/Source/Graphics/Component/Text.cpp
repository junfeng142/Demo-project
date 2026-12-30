/* This file is part of RetroFE.
 *
 * RetroFE is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * RetroFE is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with RetroFE.  If not, see <http://www.gnu.org/licenses/>.
 */


#include "Text.h"
#include "../../Utility/Log.h"
#include "../../SDL.h"
#include "../Font.h"
#include <sstream>


Text::Text( std::string text, Page &p, Font *font, float scaleX, float scaleY )
    : Component(p)
    , textData_(text)
    , fontInst_(font)
    , scaleX_(scaleX)
    , scaleY_(scaleY)
    , listMode_(false)
    , listScrollSpeed_( 60.f )
    , listScrollStartTime_( 1.5f )
    , listScrollEndTime_( 1.5f )
    , listSelected_( false )
    , listScrollTimer_( 0.f )
    , listScrollOffset_( 0.f )
    , listScrollPhase_( 0 )
    , renderedText_(NULL)
{
    allocateGraphicsMemory( );
}

Text::~Text( )
{
    freeGraphicsMemory( );
    textData_.clear();
}

void Text::freeGraphicsMemory( )
{
    Component::freeGraphicsMemory( );
    if (renderedText_) {
        SDL_FreeSurface(renderedText_);
        renderedText_ = NULL;
    }
    textData_.clear();
}

void Text::allocateGraphicsMemory( )
{
    Component::allocateGraphicsMemory( );
    renderTextToSurface();
}

void Text::setListMode( bool mode )
{
    listMode_ = mode;
    resetListScroll( );
}


void Text::setListScroll( float speed, float startTime, float endTime )
{
    listScrollSpeed_     = speed;
    listScrollStartTime_ = startTime;
    listScrollEndTime_   = endTime;
}


void Text::setListSelected( bool selected )
{
    if ( selected == listSelected_ ) return;
    listSelected_ = selected;
    /* A different entry got the highlight, start over. */
    resetListScroll( );
}


void Text::resetListScroll( )
{
    listScrollPhase_  = 0;
    listScrollTimer_  = 0.f;
    listScrollOffset_ = 0.f;
}


/* Width of the window a list item keeps for its name. */
float Text::listClipWidth( )
{
    if ( baseViewInfo.Width > 0.f )    return baseViewInfo.Width;
    if ( baseViewInfo.MaxWidth > 0.f ) return baseViewInfo.MaxWidth;
    return 0.f;
}


/* Height of the window a list item keeps for its name (row height). */
float Text::listClipHeight( )
{
    if ( baseViewInfo.Height > 0.f )    return baseViewInfo.Height;
    if ( baseViewInfo.MinHeight > 0.f ) return baseViewInfo.MinHeight;
    if ( baseViewInfo.MaxHeight > 0.f ) return baseViewInfo.MaxHeight;
    return 0.f;
}


void Text::update( float dt )
{
    Component::update( dt );

    if ( !listMode_ ) return;
    if ( !listSelected_ ) return;
    if ( !renderedText_ ) return;
    if ( scaleX_ <= 0.f ) return;

    /* A slow frame must not make the whole name jump into place. */
    if ( dt < 0.f )   dt = 0.f;
    if ( dt > 0.1f )  dt = 0.1f;

    float maxW = listClipWidth( );
    if ( maxW <= 0.f )
    {
        resetListScroll( );
        return;
    }

    float textW    = static_cast<float>(renderedText_->w) * scaleX_;
    float overflow = textW - maxW;

    /* The name fits, or scrolling was switched off: nothing to scroll. */
    if ( overflow <= 0.f || listScrollSpeed_ <= 0.f )
    {
        resetListScroll( );
        return;
    }

    if ( listScrollOffset_ > overflow ) listScrollOffset_ = overflow;

    if ( listScrollPhase_ == 0 )
    {
        /* Wait a moment on the entry before scrolling it. */
        listScrollTimer_ += dt;
        if ( listScrollTimer_ >= listScrollStartTime_ )
        {
            listScrollPhase_ = 1;
            listScrollTimer_  = 0.f;
        }
    }
    else if ( listScrollPhase_ == 1 )
    {
        /* Scroll towards the end of the name. */
        listScrollOffset_ += listScrollSpeed_ * dt;
        if ( listScrollOffset_ >= overflow )
        {
            listScrollOffset_ = overflow;
            listScrollPhase_  = 2;
            listScrollTimer_  = 0.f;
        }
    }
    else if ( listScrollPhase_ == 2 )
    {
        /* Hold the end of the name for a moment, so the tail can be read. */
        listScrollTimer_ += dt;
        if ( listScrollTimer_ >= listScrollEndTime_ )
        {
            listScrollPhase_ = 3;
            listScrollTimer_  = 0.f;
        }
    }
    else
    {
        /* Scroll back to the beginning of the name. */
        listScrollOffset_ -= listScrollSpeed_ * dt;
        if ( listScrollOffset_ <= 0.f )
        {
            resetListScroll( );
        }
    }
}


bool Text::mustRender( )
{
    /* RetroFE only redraws the page while it is idle because of this
     * function, never because of isIdle(): the page has to stay idle so
     * key presses keep being handled while a name is scrolling. */
    if ( listMode_ && listSelected_ && ( listScrollPhase_ == 1 || listScrollPhase_ == 3 ) )
    {
        return true;
    }

    return Component::mustRender( );
}


void Text::deInitializeFonts( )
{
    fontInst_->deInitialize( );
}


void Text::initializeFonts( )
{
    fontInst_->initialize( );
    renderTextToSurface();
}


void Text::setText( std::string text, int id )
{
    if ( getId( ) == id )
    {
        textData_ = text;
        /* A different name has a different width, start from the beginning. */
        resetListScroll( );
        renderTextToSurface();
    }
}


void Text::renderTextToSurface()
{
    if (renderedText_) {
        SDL_FreeSurface(renderedText_);
        renderedText_ = NULL;
    }

    if (textData_.empty()) return;

    Font* font = baseViewInfo.font ? baseViewInfo.font : fontInst_;
    if (!font) return;

    renderedText_ = font->renderText(textData_);
}


void Text::draw( )
{
    Component::draw( );

    if (!renderedText_ || baseViewInfo.Alpha <= 0.0f) return;

    if ( listMode_ )
    {
        /* List items: left-aligned, clipped to the configured width, and
         * vertically centered within the configured row height. Long names
         * are shown through a window of the row width: the window keeps its
         * size, the source rectangle slides over the name. */
        float xOrigin = baseViewInfo.XRelativeToOrigin();
        float yOrigin = baseViewInfo.YRelativeToOrigin();

        int textW = renderedText_->w;
        int textH = renderedText_->h;

        if ( textW <= 0 || textH <= 0 ) return;

        SDL_Rect srcRect;
        srcRect.x = 0;
        srcRect.y = 0;
        srcRect.w = textW;
        srcRect.h = textH;

        SDL_Rect destRect;
        destRect.w = static_cast<int>(textW * scaleX_);
        destRect.h = static_cast<int>(textH * scaleY_);

        /* Slide the window over the name when the row is narrower than it. */
        float maxW = listClipWidth( );
        if ( maxW > 0.f && maxW < static_cast<float>(destRect.w) )
        {
            int winW   = static_cast<int>(maxW);
            int maxOff = destRect.w - winW;

            float offset = listScrollOffset_;
            if ( offset < 0.f ) offset = 0.f;
            if ( offset > static_cast<float>(maxOff) ) offset = static_cast<float>(maxOff);

            int srcX = static_cast<int>(offset / scaleX_);
            if ( srcX < 0 ) srcX = 0;
            if ( srcX > textW - 1 ) srcX = textW - 1;

            int srcW = static_cast<int>(maxW / scaleX_);
            if ( srcW < 1 ) srcW = 1;
            if ( srcX + srcW > textW ) srcW = textW - srcX;

            srcRect.x = srcX;
            srcRect.w = srcW;

            destRect.w = static_cast<int>(srcW * scaleX_);
            if ( destRect.w > winW ) destRect.w = winW;
        }

        /* Clip height to the row height when one was specified. */
        float maxH = listClipHeight( );
        if ( maxH > 0.f && maxH < static_cast<float>(destRect.h) )
        {
            srcRect.h  = static_cast<int>(maxH / scaleY_);
            destRect.h = static_cast<int>(maxH);
        }

        destRect.x = static_cast<int>(xOrigin);
        destRect.y = static_cast<int>(yOrigin);

        /* Center the text inside the row when the row height is known. */
        float rowHeight = listClipHeight( );
        if ( rowHeight > 0.f && destRect.h < static_cast<int>(rowHeight) )
        {
            destRect.y += (static_cast<int>(rowHeight) - destRect.h) / 2;
        }

        /* The text is clipped above already. Do not let the renderer crop it
         * a second time against a container: a container bigger than the
         * text produced a negative crop offset, which shifted the text and
         * made the renderer read outside of the rendered surface (that is
         * what made several names bleed into each other). */
        ViewInfo drawInfo = baseViewInfo;
        drawInfo.ContainerWidth  = -1.f;
        drawInfo.ContainerHeight = -1.f;

        SDL::renderCopy(renderedText_, baseViewInfo.Alpha, &srcRect, &destRect, drawInfo);
        return;
    }

    float xOrigin = baseViewInfo.XRelativeToOrigin();
    float yOrigin = baseViewInfo.YRelativeToOrigin();

    SDL_Rect destRect;
    destRect.w = static_cast<int>(renderedText_->w * scaleX_);
    destRect.h = static_cast<int>(renderedText_->h * scaleY_);
    destRect.x = (static_cast<int>(xOrigin) > destRect.w / 2) ? (static_cast<int>(xOrigin) - destRect.w / 2) : static_cast<int>(xOrigin);
    destRect.y = (static_cast<int>(yOrigin) > destRect.h / 2) ? (static_cast<int>(yOrigin) - destRect.h / 2) : static_cast<int>(yOrigin);

    SDL::renderCopy(renderedText_, baseViewInfo.Alpha, NULL, &destRect, baseViewInfo);
}
