const int SECOND = 30;  // sim frames per second at speed 1.0
const int MINUTE = 60 * SECOND;

// Shared default for builder task timeouts, in simulation frames.
const int ASSIGN_TIMEOUT = 5 * MINUTE;

// One engine map square is eight world units.
const int SQUARE_SIZE = 8;

const AIFloat3 RgtVector(1.0f, 0.0f, 0.0f);

const float NEAR_ZERO = 1e-3f;
