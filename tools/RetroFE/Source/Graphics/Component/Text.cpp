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
        textData_ = text;
        renderTextToSurface();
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
         * are cut off with a source rectangle instead of spilling over. */
        float xOrigin = baseViewInfo.XRelativeToOrigin();
        float yOrigin = baseViewInfo.YRelativeToOrigin();
        float rowHeight = 0.f;

        int textW = renderedText_->w;
        int textH = renderedText_->h;

        SDL_Rect srcRect;
        srcRect.x = 0;
        srcRect.y = 0;
        srcRect.w = textW;
        srcRect.h = textH;

        SDL_Rect destRect;
        destRect.w = static_cast<int>(textW * scaleX_);
        destRect.h = static_cast<int>(textH * scaleY_);

        ViewInfo drawInfo;

        /* Clip width to the item width when one was specified. */
        if ( baseViewInfo.Width > 0 && baseViewInfo.Width < static_cast<float>(destRect.w) )
        {
            int maxW = static_cast<int>(baseViewInfo.Width);
            srcRect.w  = static_cast<int>(maxW / scaleX_);
            destRect.w = maxW;
        }

        /* Clip height to the row height when one was specified. */
        if ( baseViewInfo.Height > 0 && baseViewInfo.Height < static_cast<float>(destRect.h) )
        {
            int maxH = static_cast<int>(baseViewInfo.Height);
            srcRect.h  = static_cast<int>(maxH / scaleY_);
            destRect.h = maxH;
        }

        destRect.x = static_cast<int>(xOrigin);
        destRect.y = static_cast<int>(yOrigin);

        /* Center the text inside the row when the row height is known. */
        rowHeight = baseViewInfo.Height;
        if ( rowHeight <= 0 ) rowHeight = baseViewInfo.MinHeight;
        if ( rowHeight > 0 && destRect.h < static_cast<int>(rowHeight) )
        {
            destRect.y += (static_cast<int>(rowHeight) - destRect.h) / 2;
        }

        /* The text is clipped above already. Do not let the renderer crop it
         * a second time against a container: a container bigger than the
         * text produced a negative crop offset, which shifted the text and
         * made the renderer read outside of the rendered surface (that is
         * what made several names bleed into each other). */
        drawInfo = baseViewInfo;
        drawInfo.ContainerWidth  = -1.f;
        drawInfo.ContainerHeight = -1.f;

        SDL::renderCopy(renderedText_, baseViewInfo.Alpha, &srcRect, &destRect, drawInfo);
        return;
    }

    float scale = 1.0f;
    float xOrigin = baseViewInfo.XRelativeToOrigin();
    float yOrigin = baseViewInfo.YRelativeToOrigin();

    SDL_Rect destRect;
    destRect.w = static_cast<int>(renderedText_->w * scaleX_);
    destRect.h = static_cast<int>(renderedText_->h * scaleY_);
    destRect.x = (static_cast<int>(xOrigin) > destRect.w / 2) ? (static_cast<int>(xOrigin) - destRect.w / 2) : static_cast<int>(xOrigin);
    destRect.y = (static_cast<int>(yOrigin) > destRect.h / 2) ? (static_cast<int>(yOrigin) - destRect.h / 2) : static_cast<int>(yOrigin);

    SDL::renderCopy(renderedText_, baseViewInfo.Alpha, NULL, &destRect, baseViewInfo);
}
