#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/blkdev.h>
#include <linux/blk-mq.h>

#define DEV_NAME "mymodul"
#define SECTOR_SIZE 512
#define DEV_SIZE (1024 * 1024)
#define SECTORS (DEV_SIZE / SECTOR_SIZE)

static int major;
static struct blk_mq_tag_set tag_set;
static struct gendisk *disk;

static void mymodul_submit_bio(struct bio *bio)
{
    struct bio_vec bvec;
    struct bvec_iter iter;
    void *kaddr;

    if (bio_op(bio) == REQ_OP_READ) {
        bio_for_each_segment(bvec, bio, iter) {
            kaddr = kmap_local_page(bvec.bv_page);
            memset(kaddr + bvec.bv_offset, 0, bvec.bv_len);
            kunmap_local(kaddr);
        }
    }

    bio->bi_status = BLK_STS_OK;
    bio_endio(bio);
}

static blk_status_t mymodul_queue_rq(struct blk_mq_hw_ctx *hctx,
                                     const struct blk_mq_queue_data *bd)
{
    blk_mq_start_request(bd->rq);
    blk_mq_end_request(bd->rq, BLK_STS_OK);
    return BLK_STS_OK;
}

static const struct blk_mq_ops mymodul_mq_ops = {
    .submit_bio = mymodul_submit_bio,
    .queue_rq = mymodul_queue_rq,
};

static const struct block_device_operations mymodul_fops = {
    .owner = THIS_MODULE,
};

static int __init mymodul_init(void)
{
    int ret;

    major = register_blkdev(0, DEV_NAME);
    if (major < 0) {
        printk(KERN_ERR "mymodul: не удалось зарегистрировать блочное устройство\n");
        return major;
    }

    memset(&tag_set, 0, sizeof(tag_set));
    tag_set.ops = &mymodul_mq_ops;
    tag_set.nr_hw_queues = 1;
    tag_set.queue_depth = 128;
    tag_set.numa_node = NUMA_NO_NODE;
    tag_set.flags = BLK_MQ_F_SHOULD_MERGE;

    ret = blk_mq_alloc_tag_set(&tag_set);
    if (ret) {
        printk(KERN_ERR "mymodul: не удалось выделить tag set\n");
        unregister_blkdev(major, DEV_NAME);
        return ret;
    }

    disk = blk_mq_alloc_disk(&tag_set, NULL);
    if (IS_ERR(disk)) {
        printk(KERN_ERR "mymodul: не удалось выделить диск\n");
        blk_mq_free_tag_set(&tag_set);
        unregister_blkdev(major, DEV_NAME);
        return PTR_ERR(disk);
    }

    disk->major = major;
    disk->first_minor = 0;
    disk->minors = 1;
    disk->fops = &mymodul_fops;
    strscpy(disk->disk_name, DEV_NAME, DISK_NAME_LEN);
    set_capacity(disk, SECTORS);

    ret = add_disk(disk);
    if (ret) {
        printk(KERN_ERR "mymodul: не удалось добавить диск\n");
        put_disk(disk);
        blk_mq_free_tag_set(&tag_set);
        unregister_blkdev(major, DEV_NAME);
        return ret;
    }

    printk(KERN_INFO "mymodul: блочное устройство /dev/%s загружено\n", DEV_NAME);
    return 0;
}

static void __exit mymodul_exit(void)
{
    del_gendisk(disk);
    put_disk(disk);
    blk_mq_free_tag_set(&tag_set);
    unregister_blkdev(major, DEV_NAME);
    printk(KERN_INFO "mymodul: модуль выгружен\n");
}

module_init(mymodul_init);
module_exit(mymodul_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("КалякинАртём");
MODULE_DESCRIPTION("Блочное устройство, имитирующее /dev/zero");
