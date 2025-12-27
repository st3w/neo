const std = @import("std");
const c = @cImport({
    @cDefine("_XOPEN_SOURCE_EXTENDED", "1");
    @cInclude("ncurses.h");
});

const types = @import("types.zig");

pub const Cloud = struct {
    allocator: std.mem.Allocator,
    droplets: std.ArrayList(Droplet),
    lines: u16 = 25,
    cols: u16 = 80,
    charset: types.Charset = .NONE,
    chars: std.ArrayList(u21),
    user_chars: std.ArrayList(u21),
    char_pool: std.ArrayList(u21),
    glitch_pool: std.ArrayList(u21),
    glitch_pool_idx: usize = 0,
    glitch_map: std.ArrayList(bool),
    color_pair_map: std.ArrayList(c_int),
    droplet_density: f32 = 1.0,
    droplets_per_sec: f32 = 5.0,
    col_stat: std.ArrayList(types.ColumnStatus),

    chars_per_sec: f32 = 4.0,  // Slower speed for classic Matrix effect
    shading_mode: types.ShadingMode = .RANDOM,
    force_draw_everything: bool = false,
    pause: bool = false,
    full_width: bool = false,
    color: types.Color = .GREEN,
    default_background: bool = false,
    async_mode: bool = false,
    raining: bool = true,
    bold_mode: types.BoldMode = .RANDOM,
    glitch_pct: f32 = 0.1,
    glitch_low_ms: u16 = 300,
    glitch_high_ms: u16 = 400,
    glitchy: bool = true,
    short_pct: f32 = 0.5,
    die_early_pct: f32 = 0.3333333,
    linger_low_ms: u16 = 1,
    linger_high_ms: u16 = 3000,
    max_droplets_per_column: u8 = 3,
    default_to_ascii: bool = false,
    message: std.ArrayList(types.MsgChr),

    last_glitch_time: std.time.Instant = undefined,
    next_glitch_time: std.time.Instant = undefined,
    pause_time: std.time.Instant = undefined,
    last_spawn_time: std.time.Instant = undefined,

    seed: u64,

    color_mode: types.ColorMode = .MONO,
    num_color_pairs: c_int = 7,
    usr_colors: std.ArrayList(types.ColorContent),

    const Droplet = struct {
        p_cloud: ?*Cloud = null,
        is_alive: bool = false,
        is_head_crawling: bool = false,
        is_tail_crawling: bool = false,
        bound_col: u16 = 0xFFFF,
        head_put_line: u16 = 0,
        head_cur_line: u16 = 0,
        tail_put_line: u16 = 0xFFFF,
        tail_cur_line: u16 = 0,
        end_line: u16 = 0xFFFF,
        char_pool_idx: u16 = 0xFFFF,
        length: u16 = 0xFFFF,
        chars_per_sec: f32 = 0.0,
        last_time: std.time.Instant = undefined,
        head_stop_time: std.time.Instant = undefined,
        time_to_linger: u64 = 0,
        // Fractional position tracking for smooth animation
        head_pos_frac: f32 = 0.0,
        tail_pos_frac: f32 = 0.0,

        pub fn reset(self: *Droplet) void {
            self.p_cloud = null;
            self.is_alive = false;
            self.is_head_crawling = false;
            self.is_tail_crawling = false;
            self.bound_col = 0xFFFF;
            self.head_put_line = 0;
            self.head_cur_line = 0;
            self.tail_put_line = 0xFFFF;
            self.tail_cur_line = 0;
            self.end_line = 0xFFFF;
            self.char_pool_idx = 0xFFFF;
            self.length = 0xFFFF;
            self.chars_per_sec = 0.0;
            self.time_to_linger = 0;
            self.head_pos_frac = 0.0;
            self.tail_pos_frac = 0.0;
        }

        pub fn activate(self: *Droplet, cur_time: std.time.Instant) void {
            self.is_alive = true;
            self.is_head_crawling = true;
            self.is_tail_crawling = true;
            self.last_time = cur_time;
        }

        pub fn advance(self: *Droplet, cur_time: std.time.Instant) void {
            const elapsed_ns = cur_time.since(self.last_time);
            const elapsed_sec = @as(f32, @floatFromInt(elapsed_ns)) / 1.0e9;

            // Use fractional position for smooth animation
            const chars_advanced_frac = self.chars_per_sec * elapsed_sec;

            // Advance the head using fractional accumulation
            if (self.is_head_crawling) {
                self.head_pos_frac += chars_advanced_frac;
                const new_head_line = @as(u16, @intFromFloat(@floor(self.head_pos_frac)));

                if (new_head_line > self.head_put_line) {
                    self.head_put_line = new_head_line;
                    if (self.head_put_line > self.end_line) {
                        self.head_put_line = self.end_line;
                    }
                }

                if (self.head_put_line == self.end_line) {
                    self.is_head_crawling = false;
                    self.head_stop_time = cur_time;
                    if (self.time_to_linger > 0) {
                        self.is_tail_crawling = false;
                    }
                }
            }

            // Advance the tail using fractional accumulation
            if (self.is_tail_crawling and (self.head_put_line >= self.length or self.head_put_line >= self.end_line)) {
                self.tail_pos_frac += chars_advanced_frac;
                const new_tail_line = @as(u16, @intFromFloat(@floor(self.tail_pos_frac)));

                if (self.tail_put_line == 0xFFFF) {
                    if (new_tail_line > 0) {
                        self.tail_put_line = new_tail_line;
                    }
                } else if (new_tail_line > self.tail_put_line) {
                    self.tail_put_line = new_tail_line;
                }

                if (self.tail_put_line != 0xFFFF and self.tail_put_line > self.end_line) {
                    self.tail_put_line = self.end_line;
                }

                // Allow other droplets to spawn in this column
                const cloud = self.p_cloud orelse return;
                const thresh_line = cloud.lines / 4;
                if (self.tail_cur_line <= thresh_line and self.tail_put_line != 0xFFFF and self.tail_put_line > thresh_line) {
                    cloud.setColumnSpawn(self.bound_col, true);
                }
            }

            // Restart tail after lingering
            if (!self.is_tail_crawling) {
                const linger_elapsed = cur_time.since(self.head_stop_time);
                if (linger_elapsed >= self.time_to_linger) {
                    self.is_tail_crawling = true;
                }
            }

            // Kill droplet when tail reaches head
            if (self.tail_put_line != 0xFFFF and self.tail_put_line >= self.head_put_line) {
                self.is_alive = false;
            }

            self.last_time = cur_time;
        }

        pub fn draw(self: *Droplet, cur_time: std.time.Instant, draw_everything: bool) void {
            const cloud = self.p_cloud orelse return;
            var start_line: u16 = 0;

            if (self.tail_put_line != 0xFFFF) {
                // Delete very end of tail
                var line = self.tail_cur_line;
                while (line <= self.tail_put_line) : (line +%= 1) {
                    _ = c.mvaddch(@intCast(line), @intCast(self.bound_col), ' ');
                }
                self.tail_cur_line = self.tail_put_line;
                start_line = self.tail_put_line + 1;
            }

            var line = start_line;
            while (line <= self.head_put_line) : (line +%= 1) {
                const is_glitched = cloud.isGlitched(line, self.bound_col);
                const val = cloud.getChar(line, self.char_pool_idx);

                var cl = types.CharLoc.MIDDLE;
                if (self.tail_put_line != 0xFFFF and line == self.tail_put_line + 1) {
                    cl = types.CharLoc.TAIL;
                } else if (line == self.head_put_line and self.isHeadBright(cur_time)) {
                    cl = types.CharLoc.HEAD;
                }

                // Optimization: don't draw non-glitched chars between tail and head_cur_line
                if (cl == types.CharLoc.MIDDLE and line < self.head_cur_line and !is_glitched and line != self.end_line and
                    cloud.shading_mode != .DISTANCE_FROM_HEAD and !draw_everything)
                {
                    continue;
                }

                var attr = types.CharAttr{ .color_pair = 0, .is_bold = false };
                cloud.getAttr(line, self.bound_col, val, cl, &attr, cur_time, self.head_put_line, self.length);

                // Draw character with proper attributes
                if (attr.is_bold) {
                    _ = c.attron(c.A_BOLD);
                }
                if (cloud.color_mode != .MONO and attr.color_pair > 0) {
                    _ = c.attron(c.COLOR_PAIR(attr.color_pair));
                }

                // Draw the actual character (supports Unicode)
                var utf8_buf: [4]u8 = undefined;
                const utf8_len = std.unicode.utf8Encode(val, &utf8_buf) catch 1;
                utf8_buf[utf8_len] = 0; // null terminate
                _ = c.mvaddstr(@intCast(line), @intCast(self.bound_col), &utf8_buf);

                // Reset attributes
                if (cloud.color_mode != .MONO and attr.color_pair > 0) {
                    _ = c.attroff(c.COLOR_PAIR(attr.color_pair));
                }
                if (attr.is_bold) {
                    _ = c.attroff(c.A_BOLD);
                }
            }

            self.head_cur_line = self.head_put_line;
        }

        pub fn isHeadBright(self: *const Droplet, cur_time: std.time.Instant) bool {
            if (self.is_head_crawling) return true;
            const elapsed = cur_time.since(self.head_stop_time);
            return elapsed <= 100 * std.time.ns_per_ms;
        }
    };

    pub fn init(allocator: std.mem.Allocator, cm: types.ColorMode, def2ascii: bool) Cloud {
        var self: Cloud = undefined;
        self.allocator = allocator;
        self.droplets = std.ArrayList(Droplet).initCapacity(allocator, 0) catch @panic("OOM");
        self.chars = std.ArrayList(u21).initCapacity(allocator, 0) catch @panic("OOM");
        self.user_chars = std.ArrayList(u21).initCapacity(allocator, 0) catch @panic("OOM");
        self.char_pool = std.ArrayList(u21).initCapacity(allocator, 0) catch @panic("OOM");
        self.glitch_pool = std.ArrayList(u21).initCapacity(allocator, 0) catch @panic("OOM");
        self.glitch_map = std.ArrayList(bool).initCapacity(allocator, 0) catch @panic("OOM");
        self.color_pair_map = std.ArrayList(c_int).initCapacity(allocator, 0) catch @panic("OOM");
        self.col_stat = std.ArrayList(types.ColumnStatus).initCapacity(allocator, 0) catch @panic("OOM");
        self.message = std.ArrayList(types.MsgChr).initCapacity(allocator, 0) catch @panic("OOM");
        self.usr_colors = std.ArrayList(types.ColorContent).initCapacity(allocator, 0) catch @panic("OOM");

        self.lines = 25;
        self.cols = 80;
        self.charset = .NONE;
        self.droplet_density = 1.0;
        self.droplets_per_sec = 5.0;
        self.chars_per_sec = 4.0;  // Slower speed for classic Matrix effect
        self.shading_mode = .RANDOM;
        self.force_draw_everything = false;
        self.pause = false;
        self.full_width = false;
        self.color = .GREEN;
        self.default_background = true; // Use terminal default background (usually black)
        self.async_mode = false;
        self.raining = true;
        self.bold_mode = .RANDOM;
        self.glitch_pct = 0.1;
        self.glitch_low_ms = 300;
        self.glitch_high_ms = 400;
        self.glitchy = true;
        self.short_pct = 0.5;
        self.die_early_pct = 0.3333333;
        self.linger_low_ms = 1;
        self.linger_high_ms = 3000;
        self.max_droplets_per_column = 3;
        self.default_to_ascii = def2ascii;
        // Initialize timestamps later when needed
        self.color_mode = cm;
        self.num_color_pairs = 7;
        self.seed = 0x1234567;

        return self;
    }

    pub fn deinit(self: *Cloud) void {
        self.droplets.deinit(self.allocator);
        self.chars.deinit(self.allocator);
        self.user_chars.deinit(self.allocator);
        self.char_pool.deinit(self.allocator);
        self.glitch_pool.deinit(self.allocator);
        self.glitch_map.deinit(self.allocator);
        self.color_pair_map.deinit(self.allocator);
        self.col_stat.deinit(self.allocator);
        self.message.deinit(self.allocator);
        self.usr_colors.deinit(self.allocator);
    }

    pub fn rain(self: *Cloud) void {
        if (self.pause) return;

        const cur_time = std.time.Instant.now() catch unreachable;
        self.spawnDroplets(cur_time);

        if (self.force_draw_everything) {
            _ = c.clear();
        }

        // Update and draw all active droplets
        for (self.droplets.items) |*droplet| {
            if (!droplet.is_alive) continue;

            droplet.advance(cur_time);
            if (!droplet.is_alive) {
                // Droplet died, allow spawning in this column
                self.col_stat.items[droplet.bound_col].num_droplets -= 1;
                self.col_stat.items[droplet.bound_col].can_spawn = true;
            } else {
                droplet.draw(cur_time, self.force_draw_everything);
            }
        }

        // Calculate and draw message
        if (self.message.items.len > 0) {
            self.calcMessage();
            self.drawMessage();
        }

        self.force_draw_everything = false;
    }

    fn randomFloat(self: *Cloud) f32 {
        // Simple linear congruential generator for demonstration
        self.seed = self.seed *% 1103515245 +% 12345;
        return @as(f32, @floatFromInt(self.seed % 1000)) / 1000.0;
    }

    fn randomInt(self: *Cloud, max: u32) u32 {
        return @intFromFloat(self.randomFloat() * @as(f32, @floatFromInt(max)));
    }

    pub fn reset(self: *Cloud) !void {
        self.lines = @intCast(c.LINES);
        self.cols = @intCast(c.COLS);

        // Handle invalid terminal dimensions (e.g., headless environments)
        if (self.lines == 0) self.lines = 24;
        if (self.cols == 0) self.cols = 80;

        // Calculate droplets_per_sec based on screen size (like C++ version)
        // Formula: cols * density / (lines / chars_per_sec)
        const time_to_fill_screen = @as(f32, @floatFromInt(self.lines)) / self.chars_per_sec;
        self.droplets_per_sec = @as(f32, @floatFromInt(self.cols)) * self.droplet_density / time_to_fill_screen;

        // Resize droplets array based on terminal size
        const max_droplets = self.cols; // One potential droplet per column
        try self.droplets.resize(self.allocator, max_droplets);
        // Initialize all droplets as inactive
        for (self.droplets.items) |*droplet| {
            droplet.reset();
        }

        const num_droplets = @as(usize, @intFromFloat(@round(2.0 * @as(f32, @floatFromInt(self.cols)))));
        try self.droplets.resize(self.allocator, num_droplets);
        for (self.droplets.items) |*droplet| {
            droplet.* = Droplet{};
        }

        // Reset seed
        self.seed = 0x1234567;

        const screen_size = self.lines * self.cols;
        try self.glitch_map.resize(self.allocator, screen_size);
        try self.color_pair_map.resize(self.allocator, screen_size);
        try self.col_stat.resize(self.allocator, self.cols);

        for (0..screen_size) |i| {
            self.glitch_map.items[i] = self.randomFloat() <= self.glitch_pct;
            self.color_pair_map.items[i] = @as(c_int, @intCast(self.randomInt(@as(u32, @intCast(self.num_color_pairs - 1))) + 1));
        }

        // Initialize column status
        for (0..self.cols) |i| {
            self.col_stat.items[i] = types.ColumnStatus{
                .max_speed_pct = 1.0,
                .num_droplets = 0,
                .can_spawn = true,
            };
        }

        try self.char_pool.resize(self.allocator, types.CHAR_POOL_SIZE);
        try self.glitch_pool.resize(self.allocator, types.GLITCH_POOL_SIZE);

        // Build character pool based on charset
        try self.buildCharacterPool();
        try self.buildGlitchPool();

        // Reset message positions
        self.resetMessage();

        // Initialize timestamps
        const now = std.time.Instant.now() catch unreachable;
        self.last_glitch_time = now;
        self.next_glitch_time = now;
        self.pause_time = now;
        self.last_spawn_time = now;
    }

    pub fn setColumnSpeeds(self: *Cloud) void {
        for (self.col_stat.items) |*col| {
            col.max_speed_pct = if (self.async_mode) self.randomFloat() else 1.0;
        }
    }

    pub fn updateDropletSpeeds(self: *Cloud) void {
        for (self.droplets.items) |*droplet| {
            if (!droplet.is_alive) continue;
            const col_speed_pct = self.col_stat.items[droplet.bound_col].max_speed_pct;
            droplet.chars_per_sec = col_speed_pct * self.chars_per_sec;
        }
    }

    pub fn setAsync(self: *Cloud, enabled: bool) void {
        self.async_mode = enabled;
        self.setColumnSpeeds();
        self.updateDropletSpeeds();
    }

    pub fn setMessage(self: *Cloud, message: []const u8) !void {
        self.message.clearRetainingCapacity();
        for (message) |char| {
            try self.message.append(self.allocator, types.MsgChr.init(@as(u8, char)));
        }
    }

    fn resetMessage(self: *Cloud) void {
        const first_col = self.cols / 4;
        const last_col = 3 * self.cols / 4;
        const chars_per_col = last_col - first_col + 1;
        const msg_lines = @as(u16, @intCast((self.message.items.len + chars_per_col - 1) / chars_per_col));
        const first_line = self.lines / 2 - msg_lines / 2;

        var chars_remaining = self.message.items.len;
        var line = first_line;
        var col = first_col;

        if (chars_remaining < chars_per_col) {
            col += (chars_per_col - @as(u16, @intCast(chars_remaining))) / 2;
        }

        for (self.message.items) |*msg_char| {
            msg_char.draw = false;
            if (line < self.lines) {
                msg_char.line = line;
                msg_char.col = col;
                col += 1;
                if (col > last_col) {
                    col = first_col;
                    line += 1;
                }
            } else {
                msg_char.line = 0xFFFF;
                msg_char.col = 0xFFFF;
            }
            if (chars_remaining > 0) {
                chars_remaining -= 1;
            }
        }
    }

    fn calcMessage(self: *Cloud) void {
        for (self.message.items) |*msg_char| {
            if (msg_char.line == 0xFFFF or msg_char.col == 0xFFFF) {
                break;
            }

            // Check if there's already a character at this position
            const ch = c.mvinch(@intCast(msg_char.line), @intCast(msg_char.col));
            if (ch == c.ERR or ch == 0 or ch == ' ') {
                msg_char.draw = true;
            } else {
                msg_char.draw = false;
            }
        }
    }

    fn drawMessage(self: *Cloud) void {
        for (self.message.items) |msg_char| {
            if (!msg_char.draw) continue;

            const attr: c.attr_t = if (self.bold_mode == .OFF) c.A_NORMAL else c.A_BOLD;
            if (self.color_mode != .MONO) {
                _ = c.attron(c.COLOR_PAIR(@intCast(self.num_color_pairs)));
            }

            _ = c.mvaddch(@intCast(msg_char.line), @intCast(msg_char.col), @intCast(msg_char.val));
            _ = c.attroff(@intCast(attr));
        }
    }

    fn buildCharacterPool(self: *Cloud) !void {
        // Build character pool based on selected charset
        const charset = self.charset;

        // Define character ranges for each charset
        const CharRange = struct { start: u21, end: u21 };

        var ranges: [16]CharRange = undefined;
        var num_ranges: usize = 0;

        if (charset == .NONE or charset == .DEFAULT or charset == .EXTENDED_DEFAULT) {
            // Default ASCII printable characters
            ranges[num_ranges] = .{ .start = 33, .end = 126 };
            num_ranges += 1;
        } else if (charset == .KATAKANA) {
            // Katakana: U+30A1 to U+30F6
            ranges[num_ranges] = .{ .start = 0x30A1, .end = 0x30F6 };
            num_ranges += 1;
        } else if (charset == .GREEK) {
            // Greek uppercase and lowercase: U+0391 to U+03C9
            ranges[num_ranges] = .{ .start = 0x0391, .end = 0x03A9 }; // Uppercase
            num_ranges += 1;
            ranges[num_ranges] = .{ .start = 0x03B1, .end = 0x03C9 }; // Lowercase
            num_ranges += 1;
        } else if (charset == .CYRILLIC) {
            // Cyrillic: U+0410 to U+044F
            ranges[num_ranges] = .{ .start = 0x0410, .end = 0x042F }; // Uppercase
            num_ranges += 1;
            ranges[num_ranges] = .{ .start = 0x0430, .end = 0x044F }; // Lowercase
            num_ranges += 1;
        } else if (charset == .ARABIC) {
            // Arabic: U+0621 to U+064A
            ranges[num_ranges] = .{ .start = 0x0621, .end = 0x064A };
            num_ranges += 1;
        } else if (charset == .HEBREW) {
            // Hebrew: U+05D0 to U+05EA
            ranges[num_ranges] = .{ .start = 0x05D0, .end = 0x05EA };
            num_ranges += 1;
        } else if (charset == .BINARY) {
            // Binary: just 0 and 1
            ranges[num_ranges] = .{ .start = '0', .end = '1' };
            num_ranges += 1;
        } else if (charset == .HEX) {
            // Hex: 0-9, A-F
            ranges[num_ranges] = .{ .start = '0', .end = '9' };
            num_ranges += 1;
            ranges[num_ranges] = .{ .start = 'A', .end = 'F' };
            num_ranges += 1;
        } else if (charset == .BRAILLE) {
            // Braille: U+2800 to U+28FF
            ranges[num_ranges] = .{ .start = 0x2800, .end = 0x28FF };
            num_ranges += 1;
        } else if (charset == .RUNIC) {
            // Runic: U+16A0 to U+16F0
            ranges[num_ranges] = .{ .start = 0x16A0, .end = 0x16F0 };
            num_ranges += 1;
        } else if (charset == .DEVANAGARI) {
            // Devanagari: U+0904 to U+0939
            ranges[num_ranges] = .{ .start = 0x0904, .end = 0x0939 };
            num_ranges += 1;
        } else {
            // Fallback to ASCII
            ranges[num_ranges] = .{ .start = 33, .end = 126 };
            num_ranges += 1;
        }

        // Count total characters available
        var total_chars: usize = 0;
        for (0..num_ranges) |r| {
            total_chars += @as(usize, ranges[r].end - ranges[r].start + 1);
        }

        // Fill the character pool
        for (0..types.CHAR_POOL_SIZE) |i| {
            // Pick a random character from available ranges
            var char_idx = i % total_chars;
            var selected_char: u21 = 33; // fallback

            for (0..num_ranges) |r| {
                const range_size = @as(usize, ranges[r].end - ranges[r].start + 1);
                if (char_idx < range_size) {
                    selected_char = ranges[r].start + @as(u21, @intCast(char_idx));
                    break;
                }
                char_idx -= range_size;
            }

            self.char_pool.items[i] = selected_char;
        }
    }

    fn buildGlitchPool(self: *Cloud) !void {
        // Use same ASCII characters for glitching
        for (0..types.GLITCH_POOL_SIZE) |i| {
            self.glitch_pool.items[i] = @as(u21, @intCast(33 + (i % 94)));
        }
    }

    pub fn spawnDroplets(self: *Cloud, cur_time: std.time.Instant) void {
        const elapsed_ns = cur_time.since(self.last_spawn_time);
        const elapsed_sec = @as(f32, @floatFromInt(elapsed_ns)) / 1.0e9;
        const droplets_to_spawn = @min(@as(usize, @intFromFloat(@round(elapsed_sec * self.droplets_per_sec))), self.droplets.items.len);

        if (droplets_to_spawn == 0) return;

        var spawned: usize = 0;
        for (0..droplets_to_spawn) |_| {
            const col = @as(u16, @intCast(self.randomInt(@as(u32, self.cols))));
            const col_status = &self.col_stat.items[col];

            if (!col_status.can_spawn or col_status.num_droplets >= self.max_droplets_per_column) {
                continue;
            }

            // Find inactive droplet
            for (self.droplets.items) |*droplet| {
                if (!droplet.is_alive) {
                    // Fill droplet with proper parameters
                    droplet.reset();
                    droplet.p_cloud = self;
                    droplet.bound_col = col;
                    droplet.end_line = self.lines - 1;

                    // Random character pool index
                    droplet.char_pool_idx = @as(u16, @intCast(self.randomInt(types.CHAR_POOL_SIZE)));

                    // Random length
                    droplet.length = @as(u16, @intCast(self.randomInt(@as(u32, self.lines - 1)) + 1));

                    // Random speed
                    droplet.chars_per_sec = self.chars_per_sec * (0.3333333 + self.randomFloat() * 0.6666667);

                    // Time to linger (random)
                    const linger_range = @as(u32, self.linger_high_ms - self.linger_low_ms + 1);
                    const linger_ms = self.randomInt(linger_range) + @as(u32, self.linger_low_ms);
                    droplet.time_to_linger = @as(u64, linger_ms) * std.time.ns_per_ms;

                    droplet.activate(cur_time);
                    col_status.can_spawn = false;
                    col_status.num_droplets += 1;
                    spawned += 1;
                    break;
                }
            }
        }

        if (spawned > 0) {
            self.last_spawn_time = cur_time;
        }
    }

    pub fn setColor(self: *Cloud, color: types.Color) !void {
        self.color = color;
        _ = c.use_default_colors();

        // For MONO mode, don't set any colors - use terminal defaults
        if (self.color_mode == .MONO) {
            self.num_color_pairs = 0;
            return;
        }

        var bg_color: c_int = 16; // Default background color index
        if (self.color_mode == .COLOR16) {
            bg_color = 0;
        }
        if (self.default_background) {
            bg_color = -1;
        }
        // Force black background for Matrix effect visibility
        bg_color = 0;

        switch (color) {
            .GREEN => {
                if (self.color_mode == .TRUECOLOR) {
                    // Define custom RGB colors for Matrix green gradient
                    _ = c.init_color(234, 71, 141, 83);
                    _ = c.init_color(22, 149, 243, 161);
                    _ = c.init_color(28, 188, 596, 318);
                    _ = c.init_color(35, 188, 714, 397);
                    _ = c.init_color(78, 227, 925, 561);
                    _ = c.init_color(84, 271, 973, 667);
                    _ = c.init_color(159, 667, 1000, 941);
                }
                if (self.color_mode == .COLOR16) {
                    self.num_color_pairs = 2;
                    _ = c.init_pair(1, 10, @intCast(bg_color));
                    _ = c.init_pair(2, 15, @intCast(bg_color));
                } else {
                    self.num_color_pairs = 7;
                    _ = c.init_pair(1, 234, @intCast(bg_color)); // normal-4
                    _ = c.init_pair(2, 22, @intCast(bg_color)); // normal-3
                    _ = c.init_pair(3, 28, @intCast(bg_color)); // normal-2
                    _ = c.init_pair(4, 35, @intCast(bg_color)); // normal-1
                    _ = c.init_pair(5, 78, @intCast(bg_color)); // normal green
                    _ = c.init_pair(6, 84, @intCast(bg_color)); // normal green
                    _ = c.init_pair(7, 159, @intCast(bg_color)); // leading edge
                }
            },
            .USER => {
                if (self.color_mode == .TRUECOLOR) {
                    // Initialize user-defined truecolor colors
                    for (self.usr_colors.items) |color_content| {
                        if (color_content.r != 0x7FFF and color_content.g != 0x7FFF and color_content.b != 0x7FFF) {
                            _ = c.init_color(@intCast(color_content.color), @intCast(color_content.r), @intCast(color_content.g), @intCast(color_content.b));
                        }
                    }
                }
                bg_color = @intCast(self.usr_colors.items[0].color);
                self.num_color_pairs = 0;
                for (1..self.usr_colors.items.len) |i| {
                    _ = c.init_pair(@intCast(i), @intCast(self.usr_colors.items[i].color), @intCast(bg_color));
                    self.num_color_pairs += 1;
                }
            },
            else => {
                // Default to green for other colors
                if (self.color_mode == .COLOR16) {
                    self.num_color_pairs = 2;
                    _ = c.init_pair(1, 10, @intCast(bg_color));
                    _ = c.init_pair(2, 15, @intCast(bg_color));
                } else {
                    self.num_color_pairs = 7;
                    // Use bright colors from 256-color palette
                    _ = c.init_pair(1, 46, @intCast(bg_color)); // Bright green
                    _ = c.init_pair(2, 47, @intCast(bg_color)); // Bright green
                    _ = c.init_pair(3, 48, @intCast(bg_color)); // Bright green
                    _ = c.init_pair(4, 49, @intCast(bg_color)); // Bright green
                    _ = c.init_pair(5, 50, @intCast(bg_color)); // Bright green
                    _ = c.init_pair(6, 51, @intCast(bg_color)); // Bright green
                    _ = c.init_pair(7, 46, @intCast(bg_color)); // Bright green (head)
                }
            },
        }
        const screen_size = self.lines * self.cols;
        try self.color_pair_map.resize(self.allocator, screen_size);
        for (0..screen_size) |i| {
            self.color_pair_map.items[i] = @as(c_int, @intCast(self.randomInt(@as(u32, @intCast(self.num_color_pairs - 1))) + 1));
        }

        if (self.color_mode != .MONO) {
            _ = c.bkgdset(@intCast(c.COLOR_PAIR(1)));
        }
        self.force_draw_everything = true;
    }

    pub fn getAttr(self: *const Cloud, line: u16, col: u16, val: u21, ct: types.CharLoc, attr: *types.CharAttr, cur_time: std.time.Instant, head_put_line: u16, length: u16) void {
        _ = cur_time;
        _ = head_put_line;
        _ = length;
        const idx = @as(usize, col) * @as(usize, self.lines) + @as(usize, line);
        attr.color_pair = self.color_pair_map.items[idx];
        attr.is_bold = (line ^ @as(u16, @intCast(val))) % 2 == 1;

        switch (ct) {
            .TAIL => {
                attr.color_pair = 1;
                attr.is_bold = false;
            },
            .HEAD => {
                attr.color_pair = self.num_color_pairs;
                attr.is_bold = true;
            },
            .MIDDLE => {
                attr.color_pair = @min(attr.color_pair, self.num_color_pairs - 1);
                attr.color_pair = @max(attr.color_pair, 1);
            },
        }

        if (self.bold_mode == .OFF) {
            attr.is_bold = false;
        } else if (self.bold_mode == .ALL) {
            attr.is_bold = true;
        }
    }

    pub fn isGlitched(self: *const Cloud, line: u16, col: u16) bool {
        if (!self.glitchy) return false;
        const idx = @as(usize, col) * @as(usize, self.lines) + @as(usize, line);
        return self.glitch_map.items[idx];
    }

    pub fn getChar(self: *const Cloud, line: u16, char_pool_idx: u16) u21 {
        const pool_idx = @as(usize, char_pool_idx) % self.char_pool.items.len;
        const line_offset = @as(usize, line);
        const char_idx = (pool_idx + line_offset) % self.char_pool.items.len;
        return self.char_pool.items[char_idx];
    }

    pub fn setColumnSpawn(self: *Cloud, col: u16, b: bool) void {
        if (col < self.col_stat.items.len) {
            self.col_stat.items[col].can_spawn = b;
        }
    }

    pub fn togglePause(self: *Cloud) void {
        self.pause = !self.pause;
        if (self.pause) {
            self.pause_time = std.time.Instant.now() catch unreachable;
        } else {
            const now = std.time.Instant.now() catch unreachable;
            const elapsed = now.since(self.pause_time);
            _ = elapsed; // For now, just reset spawn time
            self.last_spawn_time = now;
        }
    }
};
