// Minimap: the battle from above in a corner of the screen, with the units the player's side sees.
#include "gtmod.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>

namespace
{
	const gtm_api* gt;

	struct
	{
		float show = 1, corner = 1, size = 300, range = 0, soldiers = 1;
		float toggle = VK_OEM_COMMA, zoom = VK_OEM_PERIOD;
	} set;

	const uint32_t own = 0xff9fd05a, enemy = 0xffe0503c, taken = 0xffffffff, wreck = 0xff2c2c28, edge = 0xff20231c;

	const float widths[] = { 0, 2000, 1000, 500 }; // metres across; 0 is the whole battle

	// The ground: a grid of shades that follows the middle of the map in steps of one cell.
	const int cells = 56;
	struct plot
	{
		uint8_t shade[cells][cells]; // 0 darkest
		float   left, low, step;     // step 0: nothing yet
	} shown, next;                   // the old ground stays on the map until the next one is ready
	int   known = cells;             // rows of the next one that are ready
	float area[4];

	float x0, y0, side; // the map on the screen
	float min_x, min_z, metres;

	float screen_x( float x )
	{
		return x0 + ( x - min_x ) / metres * side;
	}

	float screen_y( float z )
	{
		return y0 + side - ( z - min_z ) / metres * side; // north, +z, is up
	}

	bool on_map( const float place[3] )
	{
		return place[0] > min_x && place[0] < min_x + metres && place[2] > min_z && place[2] < min_z + metres;
	}

	// Light from the north-west shows the slopes. A few rows a frame: all at once would be felt.
	void survey()
	{
		if ( known == cells )
		{
			return;
		}
		float step = next.step;
		for ( int rows = 0; known < cells && rows < 8; ++known, ++rows )
		{
			for ( int i = 0; i < cells; ++i )
			{
				float x = next.left + ( ( float )i + 0.5f ) * step, z = next.low + ( ( float )known + 0.5f ) * step;
				float slope_x        = ( gt->ground_height( x + step / 2, z ) - gt->ground_height( x - step / 2, z ) ) / step;
				float slope_z        = ( gt->ground_height( x, z + step / 2 ) - gt->ground_height( x, z - step / 2 ) ) / step;
				next.shade[known][i] = ( uint8_t )std::clamp( 4.5f + ( slope_x - slope_z ) * 45, 0.0f, 8.0f );
			}
		}
		if ( known == cells )
		{
			shown = next;
		}
	}

	void ground()
	{
		static const uint32_t colours[] = { 0xe6383a2e, 0xe6404234, 0xe6494a3b, 0xe6525342, 0xe65b5b49, 0xe6656451, 0xe6706e5a, 0xe67c7964, 0xe6898570 };
		float                 now       = metres / ( cells - 1 ); // one cell more than fits, so that a step does not show a gap
		float                 west = floorf( min_x / now ) * now, south = floorf( min_z / now ) * now;
		if ( known == cells && ( now != next.step || west != next.left || south != next.low ) )
		{
			next.left = west, next.low = south, next.step = now, known = 0;
		}
		survey();
		const auto& [shade, left, low, step] = shown;
		gt->draw_rect( x0, y0, side, side, colours[4] );
		static float rects[cells * cells][4];
		for ( int tone = 0; tone < ( int )std::size( colours ); ++tone ) // one call for each colour: single rectangles took 3 ms
		{
			int count = 0;
			for ( int row = 0; row < cells && tone != 4; ++row )
			{
				float bottom = std::min( screen_y( low + ( float )row * step ), y0 + side ), top = std::max( screen_y( low + ( float )( row + 1 ) * step ), y0 );
				for ( int from = 0, to; from < cells; from = to )
				{
					for ( to = from + 1; to < cells && shade[row][to] == shade[row][from]; ++to )
					{
					}
					float a = std::max( screen_x( left + ( float )from * step ), x0 ), b = std::min( screen_x( left + ( float )to * step ), x0 + side );
					if ( shade[row][from] == tone && b > a && bottom > top )
					{
						float* rect = rects[count++];
						rect[0] = a, rect[1] = top, rect[2] = b - a, rect[3] = bottom - top;
					}
				}
			}
			gt->draw_rects( rects, count, colours[tone] );
		}
	}

	void grid( float s )
	{
		float line = metres > 1500 ? 500.0f : metres > 700 ? 250.0f
		                                                   : 100.0f;
		for ( float x = ceilf( min_x / line ) * line; x < min_x + metres; x += line )
		{
			gt->draw_line( screen_x( x ), y0, screen_x( x ), y0 + side, 1, 0x30000000 );
		}
		for ( float z = ceilf( min_z / line ) * line; z < min_z + metres; z += line )
		{
			gt->draw_line( x0, screen_y( z ), x0 + side, screen_y( z ), 1, 0x30000000 );
		}
		char text[16];
		snprintf( text, sizeof text, "%.0f m", ( double )line );
		float wide = line / metres * side;
		gt->draw_string( x0 + 6 * s, y0 + side - 26 * s, 15 * s, 0xffe6e6dc, text );
		gt->draw_line( x0 + 6 * s, y0 + side - 6 * s, x0 + 6 * s + wide, y0 + side - 6 * s, 2 * s, 0xffe6e6dc );
	}

	// A unit of the other side that is not seen now is only an outline where it was last.
	void mark( void* unit, bool vehicle, float s )
	{
		float place[3];
		int   known_as = gt->unit_spotted( unit, place );
		if ( known_as == GTM_HIDDEN || !on_map( place ) )
		{
			return;
		}
		float    x = screen_x( place[0] ), y = screen_y( place[2] );
		uint32_t colour = gt->unit_is_players( unit ) ? own : enemy;
		if ( !vehicle )
		{
			gtm_soldier_state man;
			if ( !gt->vehicle_of( unit ) && !gt->soldier_state( unit, &man ) && man.alive )
			{
				float size = ( unit == gt->soldier_taken() ? 6 : 4 ) * s;
				gt->draw_rect( x - size / 2 - 1, y - size / 2 - 1, size + 2, size + 2, known_as == GTM_SEEN ? edge : edge & 0x80ffffff );
				gt->draw_rect( x - size / 2, y - size / 2, size, size, unit == gt->soldier_taken() ? taken : known_as == GTM_SEEN ? colour
				                                                                                                                  : colour & 0xa0ffffff );
			}
			return;
		}
		gtm_vehicle_state state;
		if ( gt->vehicle_state( unit, &state ) )
		{
			return;
		}
		if ( known_as != GTM_SEEN )
		{
			float r = 4 * s;
			gt->draw_line( x - r, y - r, x + r, y - r, 1.5f * s, colour );
			gt->draw_line( x + r, y - r, x + r, y + r, 1.5f * s, colour );
			gt->draw_line( x + r, y + r, x - r, y + r, 1.5f * s, colour );
			gt->draw_line( x - r, y + r, x - r, y - r, 1.5f * s, colour );
			return;
		}
		colour     = !state.alive ? wreck : unit == gt->vehicle_taken() ? taken
		                                                                : colour;
		float flat = std::max( hypotf( state.forward[0], state.forward[2] ), 0.01f );
		float ax = state.forward[0] / flat * s, ay = -state.forward[2] / flat * s;
		bool  gun  = gt->vehicle_kind( unit ) == GTM_GUN;
		float body = gun ? 3.0f : 6.0f, width = gun ? 5.0f : 7.0f;
		gt->draw_line( x - ax * ( body + 1 ), y - ay * ( body + 1 ), x + ax * ( body + 1 ), y + ay * ( body + 1 ), ( width + 2 ) * s, edge );
		gt->draw_line( x - ax * body, y - ay * body, x + ax * body, y + ay * body, width * s, colour );
		if ( state.alive && state.shell >= 0 )
		{
			float heading = atan2f( state.forward[0], state.forward[2] ) + state.turret;
			gt->draw_line( x, y, x + sinf( heading ) * 13 * s, y - cosf( heading ) * 13 * s, 2 * s, colour );
		}
	}

	void render( void*, void*, void* )
	{
		if ( !gt->in_battle() )
		{
			known = cells, shown.step = next.step = 0; // the next battle can have other ground in the same area
			return;
		}
		if ( gt->key_pressed( ( int )set.toggle ) )
		{
			set.show = set.show == 0;
		}
		if ( gt->key_pressed( ( int )set.zoom ) )
		{
			set.range = ( float )( ( ( int )set.range + 1 ) % ( int )std::size( widths ) );
		}
		int w, h;
		gt->draw_size( &w, &h );
		float eye[3], ahead[3];
		if ( set.show == 0 || !h || gt->battle_area( area ) || gt->camera_get( eye, ahead ) )
		{
			return;
		}
		float s = ( float )h / 1080, gap = 20 * s;
		int   at = ( int )set.corner; // top right, bottom right, top left, bottom left
		side     = set.size * s;
		x0       = at < 2 ? ( float )w - gap - side : gap;
		// clear of the game's own bars: Steel Armor, the 32-bit game, has a compass at the top and buttons at the bottom
		constexpr bool armor = sizeof( void* ) == 4;
		y0                   = at % 2 ? ( float )h - gap - side - ( armor ? 50 * s : 0 ) : gap + ( armor ? 75 : 45 ) * s;
		float all            = std::max( area[2] - area[0], area[3] - area[1] );
		float want           = widths[std::clamp( ( int )set.range, 0, ( int )std::size( widths ) - 1 )];
		metres               = want > 0 ? std::min( want, all ) : all;

		// a part of the map follows the unit the player has, or the camera
		float             middle[3] = { eye[0], 0, eye[2] };
		gtm_vehicle_state vehicle;
		gtm_soldier_state soldier;
		if ( !gt->vehicle_state( gt->vehicle_taken(), &vehicle ) )
		{
			memcpy( middle, vehicle.position, sizeof middle );
		}
		else if ( !gt->soldier_state( gt->soldier_taken(), &soldier ) )
		{
			memcpy( middle, soldier.position, sizeof middle );
		}
		min_x = metres < all ? std::clamp( middle[0] - metres / 2, area[0], area[0] + all - metres ) : area[0];
		min_z = metres < all ? std::clamp( middle[2] - metres / 2, area[1], area[1] + all - metres ) : area[1];

		gt->draw_rect( x0 - 2 * s, y0 - 2 * s, side + 4 * s, side + 4 * s, 0xc0141612 );
		ground();
		grid( s );

		// what the camera sees
		if ( on_map( eye ) )
		{
			float half = gt->camera_fov( 0 ) / 2 * ( float )w / ( float )h, yaw = atan2f( ahead[0], ahead[2] );
			for ( float ray : { yaw - half, yaw + half } )
			{
				float dx = sinf( ray ), dy = -cosf( ray ), x = screen_x( eye[0] ), y = screen_y( eye[2] ), length = side / 4;
				length = std::min( length, dx > 0 ? ( x0 + side - x ) / dx : dx < 0 ? ( x0 - x ) / dx
				                                                                    : length );
				length = std::min( length, dy > 0 ? ( y0 + side - y ) / dy : dy < 0 ? ( y0 - y ) / dy
				                                                                    : length );
				gt->draw_line( x, y, x + dx * length, y + dy * length, 1.5f * s, 0xb0ffffff );
			}
		}
		static void* units[4096];
		for ( bool techn : { false, true } )
		{
			int count = techn || set.soldiers != 0 ? gt->units( techn ? "i_techn" : "i_human", units, ( int )std::size( units ) ) : 0;
			for ( int i = 0; i < count && i < ( int )std::size( units ); ++i )
			{
				mark( units[i], techn, s );
			}
		}
	}

	const char* const corners[] = { "top right", "bottom right", "top left", "bottom left", nullptr };
	const char* const ranges[]  = { "the whole battle", "2000 m", "1000 m", "500 m", nullptr };

	gtm_option page[] = {
		{ GTM_TOGGLE, "map", "show", "Show the minimap", &set.show, 0, 0, 0, nullptr },
		{ GTM_CHOICE, "map", "corner", "Corner of the screen", &set.corner, 0, 0, 0, corners },
		{ GTM_NUMBER, "map", "size", "Size", &set.size, 160, 700, 20, nullptr },
		{ GTM_CHOICE, "map", "range", "Shows", &set.range, 0, 0, 0, ranges },
		{ GTM_TOGGLE, "map", "soldiers", "Show soldiers", &set.soldiers, 0, 0, 0, nullptr },
		{ GTM_KEY, "keys", "toggle", "Show or hide the minimap", &set.toggle, 0, 0, 0, nullptr },
		{ GTM_KEY, "keys", "zoom", "Next range", &set.zoom, 0, 0, 0, nullptr },
	};
} // namespace

int gtm_mod_init( const gtm_api* api )
{
	if ( api->version < 4 )
	{
		api->log( "minimap: this mod needs the modkit 1.3.0 or later" );
		return 1;
	}
	gt = api;
	gt->menu( "Minimap", page, ( int )std::size( page ), nullptr, nullptr );
	gt->on_message( "i_cursor", "cursor", "render", GTM_AFTER, render, nullptr );
	return 0;
}
