#pragma once

// net: getting inputs to the server and snapshots back.
//
// Owns: the messages, how they become bytes, and the links that carry those bytes.
// Does not own: what the messages mean. `server` and `client` decide that.
//
// Start reading at messages.h (what is sent), then link.h (what carries it). fake_link.h and udp_link.h are the two
// kinds of link.
