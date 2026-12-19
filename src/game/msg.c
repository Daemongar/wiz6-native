#include "game.h"

/* WROOT: messages. MSG.DBS is read in 1 KB pages through a four-page cache;
 * a block table locates each message's page and offset. */

/* Binary search for the block containing number n. */
struct range *find_msg_block(int n)
{
	int lo;
	struct range *e;
	int mid, hi;

	hi = msg_hdr.nblocks - 1;
	lo = 0;
	while (hi >= lo) {
		mid = (hi - lo) / 2 + lo;
		e = &msg_hdr.blocks[mid];
		if (e->first > n)
			hi = mid - 1;
		else if (e->first + e->count < n)
			lo = mid + 1;
		else
			return e;
	}
	return 0;
}

void load_msg_page(int page)
{
	int i;

	for (i = 0; i < 4; i++) {
		if (msg_cache_tag[i] == page) {
			memmove(msg_page, msg_cache[i], 1024);
			msg_cur_page = page;
			return;
		}
	}
	file_seek(msg_fd, page * 1024, 0);
	file_read(msg_fd, msg_page, 1024);
	msg_cur_page = page;
	memmove(msg_cache[msg_cache_next], msg_page, 1024);
	msg_cache_tag[msg_cache_next] = page;
	msg_cache_next = (msg_cache_next + 1) % 4;
}

void get_message(int n, char *out)
{
	int off, k, len;
	struct range *e;
	char *p;
	char buf[256];

	if ((e = find_msg_block(n)) == 0) {
		msg_missing = 1;
		return;
	}
	if (e->page != msg_cur_page)
		load_msg_page(e->page);
	off = e->offset;
	k = e->first;
	while (n != k) {
		off += msg_page[off] + 1;
		k++;
	}
	len = msg_page[off];
	off++;
	k = len;
	p = buf;
	if (off + k > 1024) {
		memmove(p, &msg_page[off], 1024 - off);
		k -= 1024 - off;
		p += 1024 - off;
		load_msg_page(msg_cur_page + 1);
		off = 0;
	}
	memmove(p, &msg_page[off], k);
	buf[len] = 0;
	out[huff_decode(buf, out)] = 0;
	msg_missing = 0;
}

void print_message(int n, struct window *win, int color)
{
	char buf[80];

	get_message(n, buf);
	if (color >= 16)
		puts_font(win, buf, color - 15);
	else
		win_puts(win, buf, color);
}

void db_io(int type, void *buf, int index, int mode)
{
	char tmp[256], rec[256];
	int n;

	switch (type) {
	case 2:
	case 3:
		index = disk_hdr.maps[index];
		break;
	case 5:
		index = disk_hdr.npcs[index];
		break;
	case 7:
		index = disk_hdr.chests[index];
		break;
	case 4:
		index = disk_hdr.mons[index];
		break;
	case 8:
		index = disk_hdr.pics[index];
		break;
	}
	file_seek(db_fd, index * master.recsize[type] + disk_hdr.base[type], 0);
	if (master.packed[type] == 0) {
		if (mode == 0)
			file_read(db_fd, buf, master.recsize[type]);
		else if (mode == 1)
			file_write(db_fd, buf, master.recsize[type]);
	} else if (mode == 0) {
		file_read(db_fd, tmp, master.recsize[type]);
		if ((n = huff_decode(tmp, rec)) > master.recsize[type])
			n = master.recsize[type];
		memcpy(buf, rec, n);
	}
}
