//========= Copyright (c) 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#include "vgui_int.h"
#include <VGUI_BorderLayout.h>
#include <VGUI_LineBorder.h>
#include <VGUI_TextEntry.h>
#include <VGUI_ActionSignal.h>
#include "hud.h"
#include "cl_util.h"
#include "camera.h"
#include "kbutton.h"
#include "cvardef.h"
#include "camera.h"
#include "in_defs.h"
#include "vgui_TeamFortressViewport.h"
#include "vgui_ControlConfigPanel.h"

extern bool GetFullscreenOffset_GoldSourceVguiHack(int& x, int& y);

namespace
{

class TexturePanel : public Panel, public ActionSignal
{
private:
	int		 _bindIndex;
	TextEntry	*_textEntry;
public:
	TexturePanel() : Panel( 0, 0, 256, 276 )
	{
		_bindIndex = 2700;
		_textEntry = new TextEntry( "2700", 0, 0, 128, 20 );
		_textEntry->setParent( this );
		_textEntry->addActionSignal( this );
	}

	virtual bool isWithin( int x, int y )
	{
		return _textEntry->isWithin( x, y );
	}

	virtual void actionPerformed( Panel *panel )
	{
		char buf[256];

		_textEntry->getText( 0, buf, 256 );
		sscanf( buf, "%d", &_bindIndex);
	}
protected:
	virtual void paintBackground()
	{
			Panel::paintBackground();
			
			int wide, tall;

			getPaintSize( wide, tall );

			drawSetColor( 0, 0, 255, 0 );
			drawSetTexture( _bindIndex );
			drawTexturedRect( 0, 19, 257, 257 );
	}
};

}

static int g_rootX = 0, g_rootY = 0;
static bool g_rootMoved = false;

class CRootOriginFix : public vgui::Panel
{
public:
	CRootOriginFix() : vgui::Panel(0, 0, 0, 0)
	{
		setPaintEnabled(false);
		setPaintBackgroundEnabled(false);
		setPaintBorderEnabled(false);
	}

protected:
	void paintTraverse(bool repaint) override
	{
		vgui::Panel* root = getParent();
		int offsetX, offsetY;
		if (!root || !GetFullscreenOffset_GoldSourceVguiHack(offsetX, offsetY))
			return;

		int x, y;
		root->getPos(x, y);
		if (x == 0 && y == 0)
			return;

		g_rootX = x;
		g_rootY = y;
		g_rootMoved = true;

		root->setPos(0, 0);
		root->solveTraverse();
	}
};

class CRootOriginRestore : public vgui::Panel
{
public:
	CRootOriginRestore() : vgui::Panel(0, 0, 0, 0) {}

protected:
	void paintTraverse(bool repaint) override
	{
		vgui::Panel* root = getParent();
		if (root && g_rootMoved)
		{
			root->setPos(g_rootX, g_rootY);
			g_rootMoved = false;
		}
	}
};

using namespace vgui;

void VGui_ViewportPaintBackground( int extents[4] )
{
	int sx, sy;
	vgui::Panel* root = (vgui::Panel*)gEngfuncs.VGui_GetPanel();

	if (root && GetFullscreenOffset_GoldSourceVguiHack(sx, sy) && (sx != 0 || sy != 0))
	{
		int original[4] =
		{
			extents[0] + g_rootX, extents[1] + g_rootY,
			extents[2] + g_rootX, extents[3] + g_rootY
		};

		root->setPos(g_rootX, g_rootY);
		root->solveTraverse();

		gEngfuncs.VGui_ViewportPaintBackground(original);

		root->setPos(0, 0);
		root->solveTraverse();
		return;
	}
	gEngfuncs.VGui_ViewportPaintBackground(extents);
}

void* VGui_GetPanel()
{
	return (Panel*)gEngfuncs.VGui_GetPanel();
}

void VGui_Startup()
{
	Panel *root = (Panel*)VGui_GetPanel();
	root->setBgColor( 128, 128, 0, 0 );
	// root->setNonPainted( false );
	// root->setBorder( new LineBorder() );
	root->setLayout( new BorderLayout( 0 ) );

	// root->getSurfaceBase()->setEmulatedCursorVisible( true );

	static CRootOriginFix* originFix = nullptr;
	if (!originFix)
	{
		originFix = new CRootOriginFix();
		originFix->setParent(root);
	}

	if( gViewPort != NULL )
	{
//		root->removeChild( gViewPort );

		// free the memory
//		delete gViewPort;
//		gViewPort = NULL;

		gViewPort->Initialize();
	}
	else
	{
		gViewPort = new TeamFortressViewport( 0, 0, root->getWide(), root->getTall() );
		gViewPort->setParent( root );
	}

	/*
	TexturePanel *texturePanel = new TexturePanel();
	texturePanel->setParent( gViewPort );
	*/

	static CRootOriginRestore* originRestore = nullptr;
	if (!originRestore)
	{
		originRestore = new CRootOriginRestore();
		originRestore->setParent(root);
	}
}

void VGui_Shutdown()
{
	delete gViewPort;
	gViewPort = NULL;
}
