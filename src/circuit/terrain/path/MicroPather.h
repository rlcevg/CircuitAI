/*
 * Copyright (c) 2000-2003 Lee Thomason (www.grinninglizard.com)
 * Grinning Lizard Utilities.
 *
 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any
 * damages arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any
 * purpose, including commercial applications, and to alter it and
 * redistribute it freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must
 * not claim that you wrote the original software. If you use this
 * software in a product, an acknowledgment in the product documentation
 * would be appreciated but is not required.
 *
 * 2. Altered source versions must be plainly marked as such, and
 * must not be misrepresented as being the original software.
 *
 * 3. This notice may not be removed or altered from any source
 * distribution.
 */

/*
 * Updated and changed by Tournesol (on the TA Spring client).
 * May (currenty) only be used to compile KAI (AI for TA Spring).
 * Take care when you use it!
 *
 * This notice may not be removed or altered from any source
 *
 * As of 12 march, 2007, the following applies instead of the above notice:
 * (Tournesol gave permission to change it per e-mail)
 *
 * "All parts of the code in this file that are made by 'Tournesol' are
 * released under GPL licence."
 *
 * --Tobi Vollebregt
 */

/*
 * Changed by rlcevg. Aug 25, 2020
 */


/*
 * @mainpage MicroPather
 *
 * MicroPather is a path finder and A* solver (astar or a-star) written in platform independent
 * C++ that can be easily integrated into existing code. MicroPather focuses on being a path
 * finding engine for video games but is a generic A* solver. MicroPather is open source, with
 * a license suitable for open source or commercial use.
 *
 * An overview of using MicroPather is in the <A HREF="../readme.htm">readme</A> or
 * on the Grinning Lizard website: http://grinninglizard.com/micropather/
 */

#ifndef GRINNINGLIZARD_MICROPATHER_INCLUDED
#define GRINNINGLIZARD_MICROPATHER_INCLUDED

#include "terrain/TerrainData.h"

#include "System/type2.h"

#include <vector>
#include <cfloat>
#include <functional>
#include <limits>

#ifdef _DEBUG
	#ifndef DEBUG
		#define DEBUG
	#endif
#endif

#define FLT_BIG (FLT_MAX / 2.0)
#define COST_BASE		1.0f
#define COST_RESERVE	40.0f
#define COST_STRUCT		400.f
#define COST_BLOCKED	1000.f
#define COST_BLOCK		(COST_BLOCKED + 1.f)

/*
 * USE_LIST and USE_BINARY_HASH change the some of details the pather algorithms. They
 * are set optimally in my experiments, but different applications may benefit
 * from a different combination of these #defines.
 */

// #define USE_LIST
// #define USE_BINARY_HASH

namespace circuit {
	class CPathFinder;
	class CPathInfo;
}

namespace NSMicroPather {
	using CostFunc = std::function<float (int index)>;  // without +2 edges
	using HitFunc = std::function<bool (int2 start, int2 end)>;  // without +2 edges

	// One padded movement-grid cell's reusable search state. A node belongs to
	// the current search only if its frame equals the pather's solve generation;
	// Reuse resets the fields needed when a later search first visits it.
	class PathNode {
		// trashy trick to get rid of compiler warning because this class has a private constructor and destructor
		// (it can never be "new" or created on the stack, only by special allocators)
		friend class none;

		public:
			void Init(int _x, int _y, int _index2, unsigned _frame, float _costFromStart, PathNode* _parent) {
				x2 = _x;
				y2 = _y;
				index2 = _index2;
				costFromStart = _costFromStart;
				totalCost = _costFromStart;
				parent = _parent;
				frame = _frame;

				#ifdef USE_BINARY_HASH
				right = 0;
				#endif
				#ifdef USE_LIST
				next = 0;
				prev = 0;
				#endif
				inOpen = 0;
				inClosed = 0;
				isEndNode = 0;
			}

			inline void Reuse(unsigned _frame) {
				costFromStart = (FLT_BIG / 2.0f);
				parent = 0;
				frame = _frame;

				inOpen = 0;
				inClosed = 0;
			}

			int myIndex;  // Slot in the open min-heap while inOpen is set.
			int x2, y2, index2;  // Padded X/Y. index2 is valid only for interior cells.
			float costFromStart;	// accumulated cost; cost-map search uses a separate travel cost
			float totalCost;		// queue priority (typically known cost plus heuristic); stored to save some math
			PathNode* parent;		// the parent is used to reconstruct the path

			// Binary tree, where the 'state' is what is being compared.
			// Also used as a "next" pointer for memory layout.

			#ifdef USE_BINARY_HASH
			PathNode* right;
			#endif
			#ifdef USE_LIST
			PathNode* next, *prev;
			#endif

			// Open = queued for expansion; closed = already expanded. A lower
			// cost can reopen a cell. isEndNode is managed by the calling search.
			unsigned inOpen:1;
			unsigned inClosed:1;
			unsigned isEndNode:1;	// this must be cleared by the call that sets it
			unsigned frame:16;		// solve generation; Reset runs before it exceeds 16 bits

			#ifdef USE_LIST
			void Unlink() {
				next -> prev = prev;
				prev -> next = next;
				next = prev = 0;
			}
			void AddBefore(PathNode* addThis) {
				addThis -> next = this;
				addThis -> prev = prev;
				prev -> next = addThis;
				prev = addThis;
			}
			#ifdef DEBUG
			void CheckList() {
				assert(totalCost == FLT_BIG);

				for (PathNode* it = next; it != this; it = it -> next) {
					assert(it -> prev == this || it -> totalCost >= it -> prev -> totalCost);
					assert(it -> totalCost <= it -> next -> totalCost);
				}
			}
			#endif
			#endif

		private:
			PathNode();
			~PathNode();
	};


	// Search workspace for the coarse path grid. Each worker owns one instance:
	// searches reuse node storage and must not run concurrently on that instance.
	// Costs combine movement and threat estimates; a returned route is a plan,
	// not a guarantee that the engine can move a unit through changing terrain.
	class CMicroPather {
		friend class NSMicroPather::PathNode;

		public:
			enum {
				SOLVED,
				NO_SOLUTION,
				START_END_SAME,
			};

			/*
			 * Construct a pather for the given pathfinder and grid dimensions.
			 *
			 * @param pf		Pathfinder used for coordinate conversion.
			 * @param sizeX		Width of the unbordered path grid.
			 * @param sizeY		Height of the unbordered path grid.
			 */
			CMicroPather(const circuit::CPathFinder& pf, int sizeX, int sizeY);
			~CMicroPather();

			/*
			 * Solve for the path from start to end.
			 *
			 * @param startState	Input, the starting state for the path.
			 * @param endState		Input, the ending state for the path.
			 * @param path			Output, a vector of states that define the path. Empty if not found.
			 * @param totalCost	Output, the cost of the path, if found.
			 * @return				Success or failure, expressed as SOLVED, NO_SOLUTION, or START_END_SAME.
			 */
//			int Solve(void* startState, void* endState, VoidVec* path, float* totalCost);

			// Should not be called unless there is danger for frame overflow (16bit atm)
			void Reset();

			// The original Solve() path checksum helped compare routes while debugging.
			// The active search methods leave it at its initial value of zero.
			unsigned Checksum() const { return checksum; }

			const float* canMoveArray;
			const float* threatArray;
			CostFunc moveFun;
			CostFunc threatFun;
			const terrain::SAreaData* areaData;

			int mapSizeX;
			int mapSizeY;
			int offsets[8];
			int xEndNode, yEndNode;
			bool isRunning;

			std::vector<void*> endNodes;  // helper vector
			std::vector<void*> nodeTargets;  // helper vector

			// Install borrowed arrays and cost functions for the next search.
			// Movement indices include the blocked border; threat and terrain
			// cost indices refer to the unbordered path grid.
			void SetMapData(const float* canMoveArray, const float* threatArray,
					const CostFunc& moveFun, const CostFunc& threatFun, const terrain::SAreaData* areaData);
			// Nodes are encoded movement-grid indices (not dereferenceable
			// pointers). endNodes are acceptable stopping cells; targets guide
			// the heuristic. On success path receives unbordered grid indices
			// and cost receives the accumulated search cost.
			int FindBestPathToAnyGivenPoint(void* startNode, VoidVec& endNodes, VoidVec& targets, float maxThreat,
					IndexVec* path, float* cost);
			// Find a cell within radius grid cells of endNode. The hitTest callback
			// accepts a cell by returning true for (candidate, target) coordinates
			// in the unbordered path grid.
			int FindBestPathToPointOnRadius(void* startNode, void* endNode, int radius,
					float minThreat, float maxThreat, HitFunc hitTest,
					IndexVec* path, float* cost);
			// Find a route toward one of endNodes, accounting for howWide cells
			// of clearance. MakeCostMap instead fills costs for reachable cells.
			int FindWidePathToBus(void* startNode, VoidVec& endNodes, const int howWide,
					IndexVec* path, float* cost);
			void MakeCostMap(void* startNode, float maxThreat, std::vector<float>& costMap);

			size_t RefinePath(IndexVec& path);
			void FillPathInfo(circuit::CPathInfo& iPath);

			PathNode* GetNode(void* node) const { return &pathNodeMem[(size_t)node]; }
			bool CantMoveTo(int node) const { return canMoveArray[node] > COST_BLOCKED; }

		private:
			int CanMoveNode2Index(void* node) const {
				return CantMoveTo((size_t)node) ? -1 : pathNodeMem[(size_t)node].index2;
			}

			void GoalReached(PathNode* node, void* start, void* end, IndexVec *path);
			inline float LeastCostEstimateLocal(int nodeStartIndex);
			inline float LeastCostEstimateLocal(int xStart, int yStart);
			static inline float DiagonalDistance(int xStart, int yStart, int xEnd, int yEnd);
			inline float AxisCostEstimate(int nodeStartIndex);
			inline float AxisCostEstimate(int xStart, int yStart);
			static inline float AxisDistance(int xStart, int yStart, int xEnd, int yEnd);
			void FixStartEndNode(void** startNode, void** endNode);
			void FixNode(void** Node);

			// allocates the node array, don't call more than once
			PathNode* AllocatePathNode();

			const unsigned ALLOCATE;		// how big a block of pathnodes to allocate at once
			const unsigned BLOCKSIZE;		// how many useable pathnodes are in a block

			const circuit::CPathFinder& graph;
			PathNode* pathNodeMem;			// pointer to root of PathNode blocks
			PathNode* pathNodeMemForFree;	// pointer to root of PathNode blocks
			PathNode** heapArrayMem;		// pointer to root of a PathNode pointer array

			unsigned availMem;				// # PathNodes available in the current block
			unsigned pathNodeCount;			// the # of PathNodes in use
			unsigned frame;					// incremented with every solve, used to determine if cached data needs to be refreshed
			unsigned checksum;				// legacy value, not updated by active searches
	};
}

#endif  // GRINNINGLIZARD_MICROPATHER_INCLUDED
