/*
 * Copyright (c) 2000-2005 Lee Thomason (www.grinninglizard.com)
 *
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

#include "terrain/path/MicroPather.h"
#include "terrain/path/PathFinder.h"

#include <cstdlib>  // malloc(), free()
#include <cmath>
#include <cstdint>
#include <limits>
#include <array>
#include <functional>
//#undef NDEBUG
#include <cassert>

//#define USE_ASSERTIONS
//#define DEBUG_PATH

#define THREAT_EPSILON		1e-2f
#define MOVE_EPSILON		1e-1f

using namespace NSMicroPather;

// Binary min-heap of cells waiting to be explored. totalCost is the priority:
// for goal searches it includes the estimated remaining cost. myIndex lets
// Update move a cell upward when a cheaper route to it has been discovered.
// The backing array is reused by one search at a time and starts at index 1.
class OpenQueueBH {
public:
	OpenQueueBH(PathNode** heapArray)
		: heapArray(heapArray)
		, size(0)
	{}

	~OpenQueueBH() {}

	void Push(PathNode* pNode) {
		pNode->inOpen = 1;

		if (size > 0) {
			size++;
			heapArray[size] = pNode;
			pNode->myIndex =  size;

			int i = size;

			while((i > 1) && (heapArray[i >> 1]->totalCost > heapArray[i]->totalCost)) {
				// L("Swap them: " << i);
				PathNode* temp = heapArray[i >> 1];
				heapArray[i >> 1] = heapArray[i];
				heapArray[i] = temp;

				temp->myIndex = i;
				heapArray[i >> 1]->myIndex = i >> 1;

				i >>= 1;
			}
		} else {
			// tree was empty
			size++;
			heapArray[1] = pNode;
			pNode->myIndex = size;
		}
	}

	void Update(PathNode* pNode) {
		if (size > 1) {
			// heapify now
			int i = pNode->myIndex;

			while (i > 1 && ((heapArray[i >> 1]->totalCost) > (heapArray[i]->totalCost))) {
				// swap them
				PathNode* temp = heapArray[i >> 1];
				heapArray[i >> 1] = heapArray[i];
				heapArray[i] = temp;

				temp->myIndex = i;
				heapArray[i >> 1]->myIndex = i >> 1;
				i >>= 1;
			}
		}
	}

	PathNode* Pop() {
		// get the first one
		PathNode* min = heapArray[1];
		min->inOpen = 0;
		heapArray[1] = heapArray[size];
		size--;

		if (size == 0) {
			return min;
		}

		heapArray[1]->myIndex = 1;
		# define Parent(x) (x >> 1)
		# define Left(x)  (x << 1)
		# define Right(x) ((x << 1) + 1)

		// fix the heap
		int index = 1;
		int smalest = 1;

		bool heapFixed = false;

		while (!heapFixed) {
			index = smalest;

			const int left = Left(index);
			const int right = Right(index);

			if (left <= size && ((heapArray[left]->totalCost) < (heapArray[index]->totalCost)))
				smalest = left;
			else
				smalest = index;

			if (right <= size && ((heapArray[right]->totalCost) < (heapArray[smalest]->totalCost)))
				smalest = right;

			if (smalest != index) {
				// swap them
				PathNode* temp = heapArray[index];
				heapArray[index] = heapArray[smalest];
				heapArray[smalest] = temp;

				temp->myIndex = smalest;
				heapArray[index]->myIndex = index;
			} else {
				heapFixed = true;
			}
		}

		return min;
	}

	int Size() const { return size; }
	bool Empty() {
		return (size == 0);
	}

private:
	PathNode** heapArray;
	int size;
};


CMicroPather::CMicroPather(const circuit::CPathFinder& pf, int sizeX, int sizeY)
		: mapSizeX(sizeX + 2)  // +2 for edges
		, mapSizeY(sizeY + 2)  // +2 for edges
		, isRunning(false)
		, ALLOCATE(mapSizeX * mapSizeY)
		, BLOCKSIZE(ALLOCATE - 1)
		, graph(pf)
		, pathNodeMem(0)
		, availMem(0)
		, pathNodeCount(0)
		, frame(0)
		, checksum(0)
{
//	@param allocate		The block size that the node cache is allocated from. In some
//						cases setting this parameter will improve the perfomance of the pather.
//						- If you have a small map, for example the size of a chessboard, set allocate
//						 to be the number of states + 1. 65 for a chessboard. This will allow
//						 MicroPather to used a fixed amount of memory.
//						- If your map is large, something like 1/4 the number of possible
//						 states is good. For example, Lilith3D normally has about 16000
//						 states, so 'allocate' should be about 4000.
	AllocatePathNode();

	assert(mapSizeX >= 2);  // +2 for edges
	assert(mapSizeY >= 2);  // +2 for edges

	if (mapSizeY * mapSizeX  > (int) ALLOCATE) {
		assert(!(mapSizeY * mapSizeX  > (int)ALLOCATE));
	}

	// Tournesol: make a fixed offset array
	// ***
	// *X*
	// ***

	// smart ordering (do not change)
	offsets[0] = -1;
	offsets[1] = 1;
	offsets[2] = + mapSizeX;
	offsets[3] = - mapSizeX;
	offsets[4] = - mapSizeX - 1;
	offsets[5] = - mapSizeX + 1;
	offsets[6] = + mapSizeX - 1;
	offsets[7] = + mapSizeX + 1;
}

CMicroPather::~CMicroPather()
{
	free(pathNodeMemForFree);
	free(heapArrayMem);
}

/*
 * Old: make sure that costArray doesn't contain values below 1.0 (for speed), and below 0.0 (for eternal loop)
 * New: make sure that moveThreatFun doesn't return values below 0.0
 */
void CMicroPather::SetMapData(const float* canMoveArray, const float* threatArray,
		const CostFunc& moveFun, const CostFunc& threatFun, const terrain::SAreaData* areaData)
{
	this->canMoveArray = canMoveArray;
	this->threatArray  = threatArray;
	this->moveFun      = moveFun;
	this->threatFun    = threatFun;
	this->areaData     = areaData;
}

void CMicroPather::Reset()
{
	// L("Reseting pather, frame is: " << frame);
	for (unsigned i = 0; i < ALLOCATE; i++) {
		PathNode* directNode = &pathNodeMem[i];
		directNode->Reuse(0);
	}

	frame = 1;
}

// must only be called once...
PathNode* CMicroPather::AllocatePathNode()
{
	// Reserve one PathNode per padded movement-grid cell, including the border.
	// Interior nodes use index2 to access the unpadded path grid. Border nodes
	// have no corresponding path cell. This storage is reused across searches.
	PathNode* result = 0x0;

	if (availMem == 0) {
		PathNode* newBlock = (PathNode*) malloc(sizeof(PathNode) * ALLOCATE);
		// L("pathNodeMemForFree: " << ((unsigned) newBlock));
		pathNodeMemForFree = newBlock;
		pathNodeMem = newBlock;
		// L(" sizeof(PathNode): " << sizeof(PathNode));
		availMem = BLOCKSIZE;

		// make all the nodes in one go (step one)
		for (unsigned i = 0; i < ALLOCATE; i++) {
			result = &pathNodeMem[i];
			++pathNodeCount;
			const int y = i / mapSizeX;
			const int x = i - y * mapSizeX;
			const int index2 = (y - 1) * (mapSizeX - 2) + x - 1;
			result->Init(x, y, index2, 0, FLT_BIG, 0);
		}

		result = newBlock;
		heapArrayMem = (PathNode**) malloc(sizeof(PathNode*) * ALLOCATE);
	}
	else {
		// this is bad....
		// AllocatePathNodeCalledTwice
		assert(false);
	}

	return result;
}

void CMicroPather::GoalReached(PathNode* node, void* start, void* end, IndexVec* path)
{
	// Walk parent links from the reached cell back to the start, then store
	// unpadded grid indices in start-to-goal order. Start == end is one cell.
	path->clear();

	if (start == end) {
		path->push_back(pathNodeMem[(size_t)start].index2);
		return;
	}

	// we have reached the goal, how long is the path?
	// (used to allocate the vector which is returned)
	int count = 1;
	PathNode* it = node;

	while (it->parent) {
		++count;
		it = it->parent;
	}

	// now that the path has a known length, allocate
	// and fill the vector that will be returned
	if (count < 3) {
		// Handle the short, special case.
		path->resize(2);
		(*path)[0] = pathNodeMem[(size_t)start].index2;
		(*path)[1] = node->index2;
	}
	else {
		path->resize(count);

		(*path)[0] = pathNodeMem[(size_t)start].index2;
		(*path)[count - 1] = node->index2;

		count -= 2;
		it = node->parent;

		while (it->parent) {
			(*path)[count] = it->index2;
			it = it->parent;
			--count;
		}
	}

	#ifdef DEBUG_PATH
	printf("Path: ");
	printf("Cost = %.1f Checksum %d\n", node->costFromStart, checksum);
	#endif
}

inline float CMicroPather::LeastCostEstimateLocal(int nodeStartIndex)
{
	const int yStart = nodeStartIndex / mapSizeX;
	const int xStart = nodeStartIndex - yStart * mapSizeX;

	return LeastCostEstimateLocal(xStart, yStart);
}

inline float CMicroPather::LeastCostEstimateLocal(int xStart, int yStart)
{
	return DiagonalDistance(xStart, yStart, xEndNode, yEndNode);
}

inline float CMicroPather::DiagonalDistance(int xStart, int yStart, int xEnd, int yEnd)
{
	// Octile distance: take as many diagonal steps as possible, then the
	// remaining horizontal/vertical steps. It estimates geometry only and does
	// not include obstacles, terrain penalties, or threat.
	const int dx = abs(xStart - xEnd);
	const int dy = abs(yStart - yEnd);
//	const int strait = abs(dx - dy);
//
//	return (strait + SQRT_2 * std::min(dx, dy));

	/*
	 * Same as above but a bit less code
	 * @see http://theory.stanford.edu/~amitp/GameProgramming/Heuristics.html#diagonal-distance
	 * constexpr float D = 1.0f;
	 * constexpr float D2 = 1.4142f;  // sqrt(2)
	 * heuristic = D * (dx + dy) + (D2 - 2 * D) * min(dx, dy);
	 */
	return (dx + dy) - 0.5858f * std::min(dx, dy);
}

inline float CMicroPather::AxisCostEstimate(int nodeStartIndex)
{
	const int yStart = nodeStartIndex / mapSizeX;
	const int xStart = nodeStartIndex - yStart * mapSizeX;

	return AxisCostEstimate(xStart, yStart);
}

inline float CMicroPather::AxisCostEstimate(int xStart, int yStart)
{
	return AxisDistance(xStart, yStart, xEndNode, yEndNode);
}

inline float CMicroPather::AxisDistance(int xStart, int yStart, int xEnd, int yEnd)
{
	// Wide-path search uses only cardinal moves. This heuristic deliberately
	// returns the smaller axis distance when both differ, not their sum.
	const int dx = abs(xStart - xEnd);
	const int dy = abs(yStart - yEnd);
	if ((dx > 0) && (dy > 0)) {
		return std::min(dx, dy);
	} else if (dx > 0) {
		return dx;
	} else {
		return dy;
	}
}

void CMicroPather::FixStartEndNode(void** startNode, void** endNode)
{
	// Move a node on the one-cell padding inward and remember the adjusted end
	// coordinates for the heuristic. Inputs are encoded movement-grid indices;
	// this is not a general clamp for arbitrary out-of-range positions.
	size_t index = (size_t) *startNode;
	int y = index / mapSizeX;
	int x = index - y * mapSizeX;

	// no node can be at the edge!
	if (x == 0) {
		x = 1;
	} else if (x == mapSizeX - 1) {
		x = mapSizeX - 2;
	}

	if (y == 0) {
		y = 1;
	} else if (y == mapSizeY - 1) {
		y = mapSizeY - 2;
	}

	*startNode = (void*) static_cast<intptr_t>(y * mapSizeX + x);
	index = (size_t) *endNode;
	y = index / mapSizeX;
	x = index - y * mapSizeX;

	// no node can be at the edge!
	if (x == 0) {
		x = 1;
	} else if (x == mapSizeX - 1) {
		x = mapSizeX - 2;
	}

	if (y == 0) {
		y = 1;
	} else if (y == mapSizeY - 1) {
		y = mapSizeY - 2;
	}

	xEndNode = x;
	yEndNode = y;
	*endNode = (void*) static_cast<intptr_t>(y * mapSizeX + x);
}

void CMicroPather::FixNode(void** Node)
{
	size_t index = (size_t) *Node;
	int y = index / mapSizeX;
	int x = index - y * mapSizeX;

	assert(index >= 0);
	assert(index <= (unsigned int) ((unsigned int)mapSizeX * mapSizeY));

	// no node can be at the edge!
	if (x == 0) {
		x = 1;
	} else if (x == mapSizeX - 1) {
		x = mapSizeX - 2;
	}

	if (y == 0) {
		y = 1;
	} else if (y == mapSizeY - 1) {
		y = mapSizeY - 2;
	}

	*Node = (void*) static_cast<intptr_t>(y * mapSizeX + x);
}

/*
 * Usage example
 *
int CMicroPather::Solve(void* startNode, void* endNode, VoidVec* path, float* cost)
{
	assert(!isRunning);
	isRunning = true;
	*cost = 0.0f;

	if (startNode == endNode) {
		isRunning = false;
		return START_END_SAME;
	}

	{
		FixStartEndNode(&startNode, &endNode);

		if (!canMoveArray[(size_t) startNode]) {
			// L("Pather: trying to move from a blocked start pos");
		}
		if (!canMoveArray[(size_t) endNode]) {
			// can't move into the endNode: just fail fast
			isRunning = false;
			return NO_SOLUTION;
		}
	}

	++frame;

	if (frame > 65534) {
		// L("frame > 65534, pather reset needed");
		Reset();
	}

	// Make the priority queue
	OpenQueueBH open(heapArrayMem);

	{
		const float estToGoal = LeastCostEstimateLocal( (size_t) startNode);

		PathNode* tempStartNode = &pathNodeMem[(size_t) startNode];
		tempStartNode->Reuse(frame);
		tempStartNode->costFromStart = 0;
		tempStartNode->totalCost = estToGoal;
		open.Push(tempStartNode);
	}

	PathNode* endPathNode = &(pathNodeMem[(size_t) endNode]);

	while (!open.Empty()) {
		PathNode* node = open.Pop();

		if (node == endPathNode) {
			GoalReached(node, startNode, endNode, path);
			*cost = node->costFromStart;
			isRunning = false;
			return SOLVED;
		}
		else {
			// we have not reached the goal, add the neighbors (emulate GetNodeNeighbors)
			int indexStart = (((size_t) node) - ((size_t) pathNodeMem)) / sizeof(PathNode);

			#ifdef USE_ASSERTIONS
			const int ystart = indexStart / mapSizeX;
			const int xstart = indexStart - ystart * mapSizeX;

			// no node can be at the edge!
			assert((xstart != 0) && (xstart != mapSizeX - 1));
			assert((ystart != 0) && (ystart != mapSizeY - 1));
			#endif

			float nodeCostFromStart = node->costFromStart;

			for (int i = 0; i < 8; ++i) {
				int indexEnd = offsets[i] + indexStart;

				if (!canMoveArray[indexEnd]) {
					continue;
				}

				PathNode* directNode = &pathNodeMem[indexEnd];

				if (directNode->frame != frame) {
					directNode->Reuse(frame);
				}

				#ifdef USE_ASSERTIONS
				const int yend = indexEnd / mapSizeX;
				const int xend = indexEnd - yend * mapSizeX;

				// we can move to that spot
				assert(canMoveArray[yend * mapSizeX + xend]);

				// no node can be at the edge!
				assert((xend != 0) && (xend != mapSizeX - 1));
				assert((yend != 0) && (yend != mapSizeY - 1));
				#endif

				float newCost = nodeCostFromStart;

				newCost += (i > 3) ? costArray[indexEnd] * SQRT_2 : costArray[indexEnd];

				if (directNode->costFromStart <= newCost) {
					// do nothing, this path is not better than existing one
					continue;
				}

				// it's better, update its data
				directNode->parent = node;
				directNode->costFromStart = newCost;
				directNode->totalCost = newCost + LeastCostEstimateLocal(indexEnd);
				#ifdef USE_ASSERTIONS
				assert(((size_t) indexEnd) == ((((size_t) directNode) - ((size_t) pathNodeMem)) / sizeof(PathNode)));
				#endif

				if (directNode->inOpen) {
					open.Update(directNode);
				} else {
					directNode->inClosed = 0;
					open.Push(directNode);
				}
			}
		}

		node->inClosed = 1;
	}

	isRunning = false;
	return NO_SOLUTION;
}
*/

int CMicroPather::FindBestPathToAnyGivenPoint(void* startNode, VoidVec& endNodes,
		VoidVec& targets, float maxThreat, IndexVec* path, float* cost)
{
	// A* keeps candidate cells in a priority queue ordered by known cost plus
	// estimated remaining cost. The heuristic points toward a selected target,
	// while any marked end node can finish the search. Each expansion considers
	// eight neighbors and skips blocked or overly threatening cells.
	assert(!isRunning);
	isRunning = true;
	*cost = 0.0f;

	if (endNodes.size() <= 0) {
		// just fail fast
		isRunning = false;
		return NO_SOLUTION;
	}

	{
		// select best goal node
		void* endNode = endNodes[0];
		const int yStart = (size_t)startNode / mapSizeX;
		const int xStart = (size_t)startNode - yStart * mapSizeX;

		float leastCost = std::numeric_limits<float>::max();
		for (void*& target : targets) {
			FixNode(&target);
			const int y = (size_t)target / mapSizeX;
			const int x = (size_t)target - y * mapSizeX;
			const float cost = DiagonalDistance(xStart, yStart, x, y);

			if (leastCost > cost) {
				leastCost = cost;
				endNode = target;
			}
		}
		FixStartEndNode(&startNode, &endNode);

		if (CantMoveTo((size_t)startNode)) {
			// L("Pather: trying to move from a blocked start pos");
		}
	}

	++frame;

	if (frame > 65534) {
		// L("frame > 65534, pather reset needed");
		Reset();
	}

	// Make the priority queue
	OpenQueueBH open(heapArrayMem);

	{
		const float estToGoal = LeastCostEstimateLocal((size_t)startNode);

		PathNode* tempStartNode = &pathNodeMem[(size_t)startNode];
		tempStartNode->Reuse(frame);
		tempStartNode->costFromStart = 0;
		tempStartNode->totalCost = estToGoal;
		open.Push(tempStartNode);
	}

	// mark the endNodes
	for (void*& node : endNodes) {
		FixNode(&node);
		pathNodeMem[(size_t)node].isEndNode = 1;
	}

	while (!open.Empty()) {
		PathNode* node = open.Pop();

		if (node->isEndNode) {
			void* theEndNode = (void*) (((size_t)node - (size_t)pathNodeMem) / sizeof(PathNode));

			GoalReached(node, startNode, theEndNode, path);
			*cost = node->costFromStart;
			isRunning = false;

			// unmark the endNodes
			for (const void* node : endNodes) {
				pathNodeMem[(size_t)node].isEndNode = 0;
			}

			return SOLVED;
		} else {
			// we have not reached the goal, add the neighbors (emulate GetNodeNeighbors)
			const int indexStart = ((size_t)node - (size_t)pathNodeMem) / sizeof(PathNode);

			#ifdef USE_ASSERTIONS
			const int ystart = indexStart / mapSizeX;
			const int xstart = indexStart - ystart * mapSizeX;

			// no node can be at the edge!
			assert((xstart > 0) && (xstart < mapSizeX - 1));
			assert((ystart > 0) && (ystart < mapSizeY - 1));
			#endif

			const float nodeCostFromStart = node->costFromStart;

			for (int i = 0; i < 8; ++i) {
				const int indexEnd = offsets[i] + indexStart;

				if (CantMoveTo(indexEnd)) {
					continue;
				}

				PathNode* directNode = &pathNodeMem[indexEnd];

				const int index2 = directNode->index2;
				if (threatArray[index2] > maxThreat) {
					continue;
				}

				if (directNode->frame != frame) {
					directNode->Reuse(frame);
				}

				#ifdef USE_ASSERTIONS
				const int yend = indexEnd / mapSizeX;
				const int xend = indexEnd - yend * mapSizeX;

				// no node can be at the edge!
				assert((xend > 0) && (xend < mapSizeX - 1));
				assert((yend > 0) && (yend < mapSizeY - 1));

				// we can move to that spot
				assert(canMoveArray[yend * mapSizeX + xend]);
				#endif

				float newCost = nodeCostFromStart;
				const float nodeCost = canMoveArray[indexEnd] + moveFun(index2) + threatFun(index2);

				#ifdef USE_ASSERTIONS
				assert(nodeCost > 0.f);  // > 1.f for speed
				#endif

				newCost += (i > 3) ? nodeCost * SQRT_2 : nodeCost;

				if (directNode->costFromStart <= newCost) {
					// do nothing, this path is not better than existing one
					continue;
				}

				// it's better, update its data
				directNode->parent = node;
				directNode->costFromStart = newCost;
				directNode->totalCost = newCost + LeastCostEstimateLocal(directNode->x2, directNode->y2);

				#ifdef USE_ASSERTIONS
				assert((size_t)indexEnd == ((size_t)directNode - (size_t)pathNodeMem) / sizeof(PathNode));
				#endif

				if (directNode->inOpen) {
					open.Update(directNode);
				} else {
					directNode->inClosed = 0;
					open.Push(directNode);
				}
			}
		}

		node->inClosed = 1;
	}

	// unmark the endNodes
	for (const void* node : endNodes) {
		pathNodeMem[(size_t)node].isEndNode = 0;
	}

	isRunning = false;
	return NO_SOLUTION;
}

int CMicroPather::FindBestPathToPointOnRadius(void* startNode, void* endNode,
		int radius, float minThreat, float maxThreat, HitFunc hitTest, IndexVec* path, float* cost)
{
	// radius is in path cells measured from endNode's cell. A nonpositive
	// radius fails immediately. Any explored cell inside the circle that
	// passes hitTest can be the endpoint.
	assert(!isRunning);
	isRunning = true;
	*cost = 0.0f;

	if (radius <= 0) {
		// just fail fast
		isRunning = false;
		return NO_SOLUTION;
	}

	{
		FixStartEndNode(&startNode, &endNode);

		if (CantMoveTo((size_t)startNode)) {
			// L("Pather: trying to move from a blocked start pos");
		}
	}

	++frame;
	if (frame > 65534) {
		// L("frame > 65534, pather reset needed");
		Reset();
	}

	// make the priority queue
	OpenQueueBH open(heapArrayMem);

	{
		PathNode* tempStartNode = &pathNodeMem[(size_t)startNode];
		float estToGoal = LeastCostEstimateLocal((size_t)startNode);
		tempStartNode->Reuse(frame);
		tempStartNode->costFromStart = 0;
		tempStartNode->totalCost = estToGoal;
		open.Push(tempStartNode);
	}

	// Precompute the horizontal half-width of each row of the circular target
	// region, so the inner loop can test membership without taking square roots.
	size_t indexEnd = (size_t)endNode;
	int y = indexEnd / mapSizeX;
	int x = indexEnd - y * mapSizeX;
	std::vector<int> xend(2 * radius + 1);

	for (int a = 0; a < (2 * radius + 1); a++) {
		float z = a - radius;
		float floatsqrradius = radius * radius;
		xend[a] = int(sqrtf(floatsqrradius - z * z));

		// L("xend[a]: " << xend[a]);
		// L("xStart: " << xStart << ", xEnd: " << xEnd);
	}

	// L("yEndNode: " << yEndNode << ", xEndNode: " << xEndNode);

	while (!open.Empty()) {
		PathNode* node = open.Pop();

		const int indexStart = ((size_t)node - (size_t)pathNodeMem) / sizeof(PathNode);
		const int ystart = indexStart / mapSizeX;
		const int xstart = indexStart - ystart * mapSizeX;
		// L("counter: " << counter << ", ystart: " << ystart << ", xstart: " << xstart);

		// do a box test (slow/test, note that a <= x <= b is the same as x - a <= b - a)
		if ((y - radius <= ystart && ystart <= y + radius) && (x - radius <= xstart && xstart <= x + radius)) {
			// we are in range (x and y direction), find the relative pos from endNode
			const int relativeY = ystart - (yEndNode - radius);
			const int relativeX = abs(xstart - xEndNode);
			// L("relativeY: " << relativeY << ", relativeX: " << relativeX);

			if (relativeX <= xend[relativeY]
				&& hitTest(int2(xstart - 1, ystart - 1), int2(x - 1, y - 1)))  // index2
			{
				// L("Its a hit: " << counter);

				GoalReached(node, startNode, (void*) static_cast<intptr_t>(indexStart), path);

				*cost = node->costFromStart;
				isRunning = false;
				return SOLVED;
			}
		}

		{
			// we have not reached the goal, add the neighbors.
			#ifdef USE_ASSERTIONS
			// no node can be at the edge!
			assert(xstart > 0 && (xstart != mapSizeX - 1));
			assert(ystart > 0 && (ystart != mapSizeY - 1));
			#endif

			const float nodeCostFromStart = node->costFromStart;

			for (int i = 0; i < 8; ++i) {
				const int indexEnd = offsets[i] + indexStart;

				if (CantMoveTo(indexEnd)) {
					continue;
				}

				PathNode* directNode = &pathNodeMem[indexEnd];

				const int index2 = directNode->index2;
				if (threatArray[index2] > maxThreat) {
					continue;
				}

				if (directNode->frame != frame) {
					directNode->Reuse(frame);
				}

				#ifdef USE_ASSERTIONS
				const int yend = indexEnd / mapSizeX;
				const int xend = indexEnd - yend * mapSizeX;

				// we can move to that spot
				assert(canMoveArray[yend * mapSizeX + xend]);

				// no node can be at the edge!
				assert((xend != 0) && (xend != mapSizeX - 1));
				assert((yend != 0) && (yend != mapSizeY - 1));
				#endif

				float newCost = nodeCostFromStart;
				const float nodeCost = canMoveArray[indexEnd] + moveFun(index2)
						+ std::max(threatFun(index2) - minThreat, THREAT_BASE);

				#ifdef USE_ASSERTIONS
				assert(nodeCost > 0.f);  // > 1.f for speed
				#endif

				newCost += (i > 3) ? nodeCost * SQRT_2 : nodeCost;

				if (directNode->costFromStart <= newCost) {
					// do nothing, this path is not better than existing one
					continue;
				}

				// it's better, update its data
				directNode->parent = node;
				directNode->costFromStart = newCost;
				directNode->totalCost = newCost + LeastCostEstimateLocal(directNode->x2, directNode->y2);

				#ifdef USE_ASSERTIONS
				assert((size_t)indexEnd == ((size_t)directNode - (size_t)pathNodeMem) / sizeof(PathNode));
				#endif

				if (directNode->inOpen) {
					open.Update(directNode);
				} else {
					directNode->inClosed = 0;
					open.Push(directNode);
				}
			}
		}

		node->inClosed = 1;
	}

	isRunning = false;
	return NO_SOLUTION;
}

int CMicroPather::FindWidePathToBus(void* startNode, VoidVec& endNodes,
		const int howWide, IndexVec* path, float* cost)
{
	// This search moves through four cardinal neighbors, unlike the regular
	// eight-neighbor search. At each candidate it tests a pattern of movement
	// cells based on howWide; widths outside 1..3 use the 4-wide pattern.
	// Its cells represent an approximate reservation corridor, not an exact
	// collision test for the engine's unit footprint.
	assert(!isRunning);
	isRunning = true;
	*cost = 0.0f;

	if (endNodes.size() <= 0) {
		// just fail fast
		isRunning = false;
		return NO_SOLUTION;
	}

	{
		FixStartEndNode(&startNode, &endNodes.back());

		if (CantMoveTo((size_t)startNode)) {
			// L("Pather: trying to move from a blocked start pos");
		}
	}

	++frame;

	if (frame > 65534) {
		// L("frame > 65534, pather reset needed");
		Reset();
	}

	// Make the priority queue
	OpenQueueBH open(heapArrayMem);

	{
		const float estToGoal = AxisCostEstimate((size_t)startNode);

		PathNode* tempStartNode = &pathNodeMem[(size_t)startNode];
		tempStartNode->Reuse(frame);
		tempStartNode->costFromStart = 0;
		tempStartNode->totalCost = estToGoal;
		open.Push(tempStartNode);
	}

	while (!open.Empty()) {
		PathNode* node = open.Pop();

		if (node->isEndNode) {
			void* theEndNode = (void*)(((size_t)node - (size_t)pathNodeMem) / sizeof(PathNode));

			GoalReached(node, startNode, theEndNode, path);
			*cost = node->costFromStart;
			isRunning = false;

			// unmark the endNodes
			for (const void* node : endNodes) {
				pathNodeMem[(size_t)node].isEndNode = 0;
			}

			return SOLVED;
		} else {
			// we have not reached the goal, add the neighbors (emulate GetNodeNeighbors)
			const int indexStart = ((size_t)node - (size_t)pathNodeMem) / sizeof(PathNode);

			#ifdef USE_ASSERTIONS
			const int ystart = indexStart / mapSizeX;
			const int xstart = indexStart - ystart * mapSizeX;

			// no node can be at the edge!
			assert((xstart > 0) && (xstart < mapSizeX - 1));
			assert((ystart > 0) && (ystart < mapSizeY - 1));
			#endif

			const float nodeCostFromStart = node->costFromStart;

			// A candidate is usable only if all cells in its selected width
			// pattern pass the movement-cost threshold. Some patterns are not
			// filled squares (for example width 3 tests a five-cell cross).
			for (int i = 0; i < 4; ++i) {
				const int indexEnd = offsets[i] + indexStart;

				switch (howWide) {
					case 1:
						if (CantMoveTo(indexEnd)) {
							continue;
						}
						break;
					case 2:
						if (CantMoveTo(indexEnd) || CantMoveTo(indexEnd + 1)
							|| CantMoveTo(indexEnd + mapSizeX) || CantMoveTo(indexEnd + mapSizeX + 1))
						{
							continue;
						}
						break;
					case 3:
						if (CantMoveTo(indexEnd) || CantMoveTo(indexEnd - 1) || CantMoveTo(indexEnd + 1)
							|| CantMoveTo(indexEnd - mapSizeX) || CantMoveTo(indexEnd + mapSizeX))  // offsets[0..3]
						{
							continue;
						}
						break;
					case 4:
					default:
						auto check4 = [this](const int indexEnd) {
							for (int k = -1; k < 3; ++k) {
								for (int j = -1; j < 3; ++j) {
									if (CantMoveTo(indexEnd + k * mapSizeX + j)) {
										return true;
									}
								}
							}
							return false;
						};
						if (check4(indexEnd)) {
							continue;
						}
						break;
				}

				PathNode* directNode = &pathNodeMem[indexEnd];

				if (directNode->frame != frame) {
					directNode->Reuse(frame);
				}

				#ifdef USE_ASSERTIONS
				const int yend = indexEnd / mapSizeX;
				const int xend = indexEnd - yend * mapSizeX;

				// no node can be at the edge!
				assert((xend > 0) && (xend < mapSizeX - 1));
				assert((yend > 0) && (yend < mapSizeY - 1));

				// we can move to that spot
				assert(canMoveArray[yend * mapSizeX + xend]);
				#endif

				float newCost = nodeCostFromStart;
				float nodeCost = moveFun(directNode->index2);
				switch (howWide) {
					case 1:
						nodeCost += canMoveArray[indexEnd];
						break;
					case 2:
						nodeCost += canMoveArray[indexEnd] + canMoveArray[indexEnd + 1] + canMoveArray[indexEnd + mapSizeX];
						break;
					case 3:
						nodeCost += canMoveArray[indexEnd] + canMoveArray[indexEnd - 1] + canMoveArray[indexEnd + 1] + canMoveArray[indexEnd - mapSizeX] + canMoveArray[indexEnd + mapSizeX];
						break;
					case 4:
					default:
						for (int k = -1; k < 3; ++k) {
							for (int j = -1; j < 3; ++j) {
								nodeCost += canMoveArray[indexEnd + k * mapSizeX + j];
							}
						}
						break;
				}

				#ifdef USE_ASSERTIONS
				assert(nodeCost > 0.f);  // > 1.f for speed
				#endif

				newCost += nodeCost;

				if (directNode->costFromStart <= newCost) {
					// do nothing, this path is not better than existing one
					continue;
				}

				// it's better, update its data
				directNode->parent = node;
				directNode->costFromStart = newCost;
				directNode->totalCost = newCost + AxisCostEstimate(directNode->x2, directNode->y2);

				#ifdef USE_ASSERTIONS
				assert((size_t)indexEnd == ((size_t)directNode - (size_t)pathNodeMem) / sizeof(PathNode));
				#endif

				if (directNode->inOpen) {
					open.Update(directNode);
				} else {
					directNode->inClosed = 0;
					open.Push(directNode);
				}
			}
		}

		node->inClosed = 1;
	}

	// unmark the endNodes
	for (const void* node : endNodes) {
		pathNodeMem[(size_t)node].isEndNode = 0;
	}

	isRunning = false;
	return NO_SOLUTION;
}

void CMicroPather::MakeCostMap(void* startNode, float maxThreat, std::vector<float>& costMap)
{
	// Seed the start cell at zero even if it is blocked or above maxThreat.
	// Explore outward without a goal heuristic. totalCost chooses which route
	// to expand, while costFromStart is written to the output map. Both include
	// threat. The output cost treats small reservations differently from
	// structure-sized movement costs.
	assert(!isRunning);
	isRunning = true;

	{
		FixNode(&startNode);

		if (CantMoveTo((size_t)startNode)) {
			// L("Pather: trying to move from a blocked start pos");
		}
	}

	++frame;

	if (frame > 65534) {
		// L("frame > 65534, pather reset needed");
		Reset();
	}

	// Make the priority queue
	OpenQueueBH open(heapArrayMem);

	{
		PathNode* tempStartNode = &pathNodeMem[(size_t)startNode];
		tempStartNode->Reuse(frame);
		tempStartNode->costFromStart = 0;
		tempStartNode->totalCost = 0;
		open.Push(tempStartNode);
	}

	while (!open.Empty()) {
		PathNode* node = open.Pop();

		// we have not reached the goal, add the neighbors (emulate GetNodeNeighbors)
		const int indexStart = ((size_t)node - (size_t)pathNodeMem) / sizeof(PathNode);

		#ifdef USE_ASSERTIONS
		const int ystart = indexStart / mapSizeX;
		const int xstart = indexStart - ystart * mapSizeX;

		// no node can be at the edge!
		assert((xstart != 0) && (xstart != mapSizeX - 1));
		assert((ystart != 0) && (ystart != mapSizeY - 1));
		#endif

		float nodeCostFromStart = node->totalCost;  // replacing costFromStart by totalCost as there's no heuristic
		// Preserve the output cost separately from the queue's cost. It still
		// includes threat and charges the base movement cost for low penalties.
		float travelNumFromStart = node->costFromStart;
		costMap[node->index2] = travelNumFromStart;

		for (int i = 0; i < 8; ++i) {
			const int indexEnd = offsets[i] + indexStart;

			if (CantMoveTo(indexEnd)) {
				continue;
			}

			PathNode* directNode = &pathNodeMem[indexEnd];

			const float threat = threatArray[directNode->index2];
			if (threat > maxThreat) {
				continue;
			}

			if (directNode->frame != frame) {
				directNode->Reuse(frame);
				directNode->totalCost = directNode->costFromStart;
			}

			#ifdef USE_ASSERTIONS
			const int yend = indexEnd / mapSizeX;
			const int xend = indexEnd - yend * mapSizeX;

			// we can move to that spot
			assert(canMoveArray[yend * mapSizeX + xend]);

			// no node can be at the edge!
			assert((xend != 0) && (xend != mapSizeX - 1));
			assert((yend != 0) && (yend != mapSizeY - 1));
			#endif

			float newCost = nodeCostFromStart;
			const float nodeCost = canMoveArray[indexEnd] + threat;

			#ifdef USE_ASSERTIONS
			assert(nodeCost > 0.f);  // > 1.f for speed
			#endif

			newCost += (i > 3) ? nodeCost * SQRT_2 : nodeCost;

			if (directNode->totalCost <= newCost) {
				// do nothing, this path is not better than existing one
				continue;
			}

			// it's better, update its data
			directNode->parent = node;
			const float travelCost = ((canMoveArray[indexEnd] >= COST_STRUCT * 3 / 4) ? canMoveArray[indexEnd] : COST_BASE) + threat;
			directNode->costFromStart = travelNumFromStart + ((i > 3) ? travelCost * SQRT_2 : travelCost);
			directNode->totalCost = newCost;
			#ifdef USE_ASSERTIONS
			assert((size_t)indexEnd == ((size_t)directNode - (size_t)pathNodeMem) / sizeof(PathNode));
			#endif

			if (directNode->inOpen) {
				open.Update(directNode);
			} else {
				directNode->inClosed = 0;
				open.Push(directNode);
			}
		}

		node->inClosed = 1;
	}

	isRunning = false;
}

size_t CMicroPather::RefinePath(IndexVec& path)
{
	// Try skipping initial waypoints along a straight line. The start and the
	// cells along the line must stay at or below THREAT_EPSILON. For each cell
	// after the start, check blockage separately from its extra terrain penalty
	// (moveFun), which must be at most the start cell's penalty plus MOVE_EPSILON.
	// Return the index of the first remaining waypoint in the grid path.
	if (threatArray[path[0]] > THREAT_EPSILON) {
		return 0;
	}

	int x0, y0;
	graph.PathIndex2MoveXY(path[0], &x0, &y0);

	const float moveCost = moveFun(path[0]) + MOVE_EPSILON;

	// All octant line draw
	auto IsStraightLine = [this, x0, y0, moveCost](int index) {
		// TODO: Remove node<->(x,y) conversions;
		//       Use Bresenham's 1-octant line algorithm
		int x1, y1;
		graph.PathIndex2MoveXY(index, &x1, &y1);

		const int dx =  abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
		const int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
		int err = dx + dy;  // error value e_xy
		for (int x = x0, y = y0;;) {
			const int e2 = 2 * err;
			if (e2 >= dy) {  // e_xy + e_x > 0
				if (x == x1) break;
				err += dy; x += sx;
			}
			if (e2 <= dx) {  // e_xy + e_y < 0
				if (y == y1) break;
				err += dx; y += sy;
			}

			int idx = CanMoveNode2Index(graph.MoveXY2MoveNode(x, y));
			if ((idx < 0) || (threatArray[idx] > THREAT_EPSILON) || (moveFun(idx) > moveCost)) {
				return false;
			}
		}
		return true;
	};

	// The path starts at the start cell and ends at the reached cell, which
	// can be the same node. The former limit of 10 candidate waypoints is disabled.
	int l = 1;
	int r = /*std::min<int>(*/path.size() - 1/*, 10)*/;

	while (l <= r) {
		int m = (l + r) / 2;  // floor
		if (IsStraightLine(path[m])) {
			l = m + 1;  // ignore left half
		} else {
			r = m - 1;  // ignore right half
		}
	}

	return l - 1;
}

void CMicroPather::FillPathInfo(circuit::CPathInfo& iPath)
{
	if (iPath.isEndPos) {
		float3 pos = graph.PathIndex2Pos(iPath.path.back());
		pos.y = areaData->GetElevationAt(pos.x, pos.z);
		iPath.posPath.push_back(pos);
	} else {
		iPath.start = RefinePath(iPath.path);
		iPath.posPath.reserve(iPath.path.size() - iPath.start);

		// NOTE: only first few positions actually used due to frequent recalc.
		for (size_t i = iPath.start; i < iPath.path.size(); ++i) {
			float3 pos = graph.PathIndex2Pos(iPath.path[i]);
			pos.y = areaData->GetElevationAt(pos.x, pos.z);
			iPath.posPath.push_back(pos);
		}
	}
}
