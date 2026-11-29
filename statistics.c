#include <stdint.h>
#include <sys/stat.h>
#include <stdio.h>
#include <unistd.h>
#include "dir.h"
#include "node.h"
#include "statistics.h"
#include "locks.h"

/* Recursive helper function */
static void collect_node_statistics(
    struct node *node,
    struct fs_statistics *stats)
{
    if (node == NULL)
        return;

    rwmutex_read_lock(&node->lock);
    mode_t mode = node->vstat.st_mode;
    off_t size = node->vstat.st_size;
    rwmutex_read_unlock(&node->lock);

    if (S_ISREG(mode)) {
        stats->files++;
        stats->total_bytes += size;
    }
    else if (S_ISLNK(mode)) {
        stats->symlinks++;
    }
    else if (S_ISDIR(mode)) {
        stats->directories++;

        struct direntry *entry =
            (struct direntry *)node->data;

        while (entry != NULL) {
            collect_node_statistics(entry->node, stats);
            entry = entry->next;
        }
    }
}

/* Collect and print filesystem statistics */
void collect_statistics(struct node *root)
{
        struct fs_statistics stats = {0};
        
        /* Traverse the filesystem from its root */
        collect_node_statistics(root, &stats);
        
        /* Print the collected statistics */
        fprintf(stderr,
                "[MEMFS STATS] Files: %zu, "
                "Directories: %zu, "
                "Symlinks: %zu, "
                "Total bytes: %lu\n",
                stats.files,
                stats.directories,
                stats.symlinks,
                stats.total_bytes);
}
