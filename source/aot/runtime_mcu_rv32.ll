; ModuleID = 'source/aot/runtime.c'
source_filename = "source/aot/runtime.c"
target datalayout = "e-m:e-p:32:32-i64:64-n32-S128"
target triple = "riscv32-unknown-unknown-elf"

@stdin = external dso_local local_unnamed_addr global ptr, align 4
@stdout = external dso_local local_unnamed_addr global ptr, align 4
@stderr = external dso_local local_unnamed_addr global ptr, align 4
@.str = private unnamed_addr constant [17 x i8] c"lepus build: %s\0A\00", align 1
@.str.1 = private unnamed_addr constant [55 x i8] c"\E7\A7\BB\E4\BD\8D\E4\BD\8D\E6\95\B0\E8\B6\85\E5\87\BA\E6\95\B4\E6\95\B0\E4\BD\8D\E5\AE\BD\EF\BC\88\E6\9C\89\E6\95\88\E8\8C\83\E5\9B\B4 0..63\EF\BC\89\00", align 1
@.str.2 = private unnamed_addr constant [13 x i8] c"\E6\B5\AE\E7\82\B9\E9\99\A4\E9\9B\B6\00", align 1
@.str.3 = private unnamed_addr constant [13 x i8] c"\E6\95\B4\E6\95\B0\E9\99\A4\E9\9B\B6\00", align 1
@.str.4 = private unnamed_addr constant [72 x i8] c"\E6\95\B4\E6\95\B0\E9\99\A4\E6\B3\95\E6\BA\A2\E5\87\BA\EF\BC\9A\E6\9C\80\E5\B0\8F\E8\B4\9F\E6\95\B0\E9\99\A4\E4\BB\A5 -1 \E7\9A\84\E7\BB\93\E6\9E\9C\E8\B6\85\E5\87\BA int64 \E8\8C\83\E5\9B\B4\00", align 1
@.str.6 = private unnamed_addr constant [31 x i8] c"\E5\A4\8D\E5\88\B6\E5\AD\97\E7\AC\A6\E4\B8\B2\E6\97\B6\E5\86\85\E5\AD\98\E4\B8\8D\E8\B6\B3\00", align 1
@lepus_data_size = external dso_local local_unnamed_addr constant i64, align 8
@.str.7 = private unnamed_addr constant [37 x i8] c"%s\E8\B6\8A\E7\95\8C\EF\BC\9A\E4\B8\8B\E6\A0\87 %lld\EF\BC\8C\E9\95\BF\E5\BA\A6 %lld\00", align 1
@.str.8 = private unnamed_addr constant [15 x i8] c"%s\EF\BC\9A\E7\A9\BA\E6\8C\87\E9\92\88\00", align 1
@lepus_fmt_at = internal unnamed_addr global i64 0, align 8
@lepus_fmt_pos = internal unnamed_addr global i32 0, align 4
@.str.9 = private unnamed_addr constant [16 x i8] c"-+ #0123456789.\00", align 1
@.str.10 = private unnamed_addr constant [8 x i8] c"hlLqjzt\00", align 1
@.str.11 = private unnamed_addr constant [6 x i8] c"%s.*s\00", align 1
@.str.12 = private unnamed_addr constant [9 x i8] c"gGeEfFaA\00", align 1
@.str.13 = private unnamed_addr constant [3 x i8] c"%s\00", align 1
@.str.14 = private unnamed_addr constant [3 x i8] c".3\00", align 1
@.str.15 = private unnamed_addr constant [5 x i8] c"%s%c\00", align 1
@.str.16 = private unnamed_addr constant [7 x i8] c"%sll%c\00", align 1
@.str.17 = private unnamed_addr constant [6 x i8] c"%slld\00", align 1
@.str.18 = private unnamed_addr constant [1 x i8] zeroinitializer, align 1
@.str.19 = private unnamed_addr constant [34 x i8] c"\E8\AF\BB\E5\8F\96\E6\A0\87\E5\87\86\E8\BE\93\E5\85\A5\E6\97\B6\E5\86\85\E5\AD\98\E4\B8\8D\E8\B6\B3\00", align 1
@.str.20 = private unnamed_addr constant [65 x i8] c"readLine \E4\B8\8D\E6\8E\A5\E5\8F\97\E9\9B\B6\E5\AD\97\E8\8A\82\EF\BC\8CString \E4\B8\8D\E8\83\BD\E5\8C\85\E5\90\AB\E5\86\85\E5\B5\8C\E9\9B\B6\E5\AD\97\E8\8A\82\00", align 1
@.str.21 = private unnamed_addr constant [22 x i8] c"\E6\A0\87\E5\87\86\E8\BE\93\E5\85\A5\E8\A1\8C\E8\BF\87\E9\95\BF\00", align 1
@.str.22 = private unnamed_addr constant [5 x i8] c"%.*f\00", align 1
@.str.23 = private unnamed_addr constant [25 x i8] c"\E6\B5\AE\E7\82\B9\E6\95\B0\E6\A0\BC\E5\BC\8F\E5\8C\96\E5\A4\B1\E8\B4\A5\00", align 1
@.str.24 = private unnamed_addr constant [4 x i8] c"%lf\00", align 1
@.str.25 = private unnamed_addr constant [5 x i8] c"%lld\00", align 1
@.str.26 = private unnamed_addr constant [3 x i8] c"%g\00", align 1
@.str.27 = private unnamed_addr constant [7 x i8] c"\E4\B8\8B\E6\A0\87\00", align 1
@.str.28 = private unnamed_addr constant [7 x i8] c"\E8\AE\BF\E9\97\AE\00", align 1
@.str.29 = private unnamed_addr constant [59 x i8] c"\E5\BC\95\E7\94\A8\E5\B0\9A\E6\9C\AA\E7\BB\91\E5\AE\9A\E6\9C\89\E6\95\88\E5\85\83\E7\B4\A0\EF\BC\9B\E7\BC\BA\E7\9C\81\E5\80\BC\E8\AF\B7\E4\BD\BF\E7\94\A8 Option\00", align 1
@.str.30 = private unnamed_addr constant [6 x i8] c"panic\00", align 1

; Function Attrs: mustprogress nofree norecurse nosync nounwind willreturn memory(read, argmem: none, inaccessiblemem: none, target_mem: none)
define dso_local ptr @lepus_standard_stream(i32 noundef %0) local_unnamed_addr #0 {
  %2 = icmp eq i32 %0, 0
  br i1 %2, label %3, label %5

3:                                                ; preds = %1
  %4 = load ptr, ptr @stdin, align 4, !tbaa !10
  br label %10

5:                                                ; preds = %1
  %6 = icmp eq i32 %0, 1
  %7 = load ptr, ptr @stdout, align 4
  %8 = load ptr, ptr @stderr, align 4
  %9 = select i1 %6, ptr %7, ptr %8
  br label %10

10:                                               ; preds = %5, %3
  %11 = phi ptr [ %4, %3 ], [ %9, %5 ]
  ret ptr %11
}

; Function Attrs: nounwind
define dso_local void @lepus_panic(ptr noundef %0) local_unnamed_addr #1 {
  tail call void @lepus_host_raise_callback_error(ptr noundef %0) #7
  %2 = load ptr, ptr @stdout, align 4, !tbaa !10
  %3 = tail call i32 @fflush(ptr noundef %2) #7
  %4 = load ptr, ptr @stderr, align 4, !tbaa !10
  %5 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %4, ptr noundef nonnull @.str, ptr noundef %0) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  ret void
}

declare dso_local void @lepus_host_raise_callback_error(ptr noundef) local_unnamed_addr #2

declare dso_local i32 @fflush(ptr noundef) local_unnamed_addr #2

declare dso_local i32 @fprintf(ptr noundef, ptr noundef, ...) local_unnamed_addr #2

declare dso_local void @lepus_host_trace() local_unnamed_addr #2

declare dso_local void @exit(i32 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local void @lepus_check_shift(i64 noundef %0) local_unnamed_addr #1 {
  %2 = icmp ugt i64 %0, 63
  br i1 %2, label %3, label %8

3:                                                ; preds = %1
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.1) #7
  %4 = load ptr, ptr @stdout, align 4, !tbaa !10
  %5 = tail call i32 @fflush(ptr noundef %4) #7
  %6 = load ptr, ptr @stderr, align 4, !tbaa !10
  %7 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %6, ptr noundef nonnull @.str, ptr noundef nonnull @.str.1) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %8

8:                                                ; preds = %1, %3
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_check_real_divisor(double noundef %0) local_unnamed_addr #1 {
  %2 = fcmp oeq double %0, 0.000000e+00
  br i1 %2, label %3, label %8

3:                                                ; preds = %1
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.2) #7
  %4 = load ptr, ptr @stdout, align 4, !tbaa !10
  %5 = tail call i32 @fflush(ptr noundef %4) #7
  %6 = load ptr, ptr @stderr, align 4, !tbaa !10
  %7 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %6, ptr noundef nonnull @.str, ptr noundef nonnull @.str.2) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %8

8:                                                ; preds = %3, %1
  ret void
}

; Function Attrs: nounwind
define dso_local noundef i64 @lepus_integer_divide(i64 noundef %0, i64 noundef %1, i32 noundef %2, i32 noundef %3) local_unnamed_addr #1 {
  %5 = icmp eq i64 %1, 0
  br i1 %5, label %6, label %11

6:                                                ; preds = %4
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.3) #7
  %7 = load ptr, ptr @stdout, align 4, !tbaa !10
  %8 = tail call i32 @fflush(ptr noundef %7) #7
  %9 = load ptr, ptr @stderr, align 4, !tbaa !10
  %10 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %9, ptr noundef nonnull @.str, ptr noundef nonnull @.str.3) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %11

11:                                               ; preds = %6, %4
  %12 = icmp eq i32 %2, 0
  br i1 %12, label %19, label %13

13:                                               ; preds = %11
  %14 = icmp eq i32 %3, 0
  br i1 %14, label %17, label %15

15:                                               ; preds = %13
  %16 = urem i64 %0, %1
  br label %36

17:                                               ; preds = %13
  %18 = udiv i64 %0, %1
  br label %36

19:                                               ; preds = %11
  %20 = icmp eq i64 %0, -9223372036854775808
  %21 = icmp eq i64 %1, -1
  %22 = and i1 %20, %21
  br i1 %22, label %23, label %30

23:                                               ; preds = %19
  %24 = icmp eq i32 %3, 0
  br i1 %24, label %25, label %36

25:                                               ; preds = %23
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.4) #7
  %26 = load ptr, ptr @stdout, align 4, !tbaa !10
  %27 = tail call i32 @fflush(ptr noundef %26) #7
  %28 = load ptr, ptr @stderr, align 4, !tbaa !10
  %29 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %28, ptr noundef nonnull @.str, ptr noundef nonnull @.str.4) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %30

30:                                               ; preds = %25, %19
  %31 = icmp eq i32 %3, 0
  br i1 %31, label %34, label %32

32:                                               ; preds = %30
  %33 = srem i64 %0, %1
  br label %36

34:                                               ; preds = %30
  %35 = sdiv i64 %0, %1
  br label %36

36:                                               ; preds = %32, %34, %23, %15, %17
  %37 = phi i64 [ 0, %23 ], [ %18, %17 ], [ %16, %15 ], [ %33, %32 ], [ %35, %34 ]
  ret i64 %37
}

; Function Attrs: nounwind
define dso_local void @lepus_init() local_unnamed_addr #1 {
  tail call void @lepus_host_init() #7
  ret void
}

declare dso_local void @lepus_host_init() local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local void @lepus_finish() local_unnamed_addr #1 {
  %1 = load ptr, ptr @stdout, align 4, !tbaa !10
  %2 = tail call i32 @fflush(ptr noundef %1) #7
  tail call void @lepus_host_finish() #7
  ret void
}

declare dso_local void @lepus_host_finish() local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local i64 @lepus_alloc(i64 noundef %0) local_unnamed_addr #1 {
  %2 = tail call i64 @lepus_host_allocate(i64 noundef %0) #7
  ret i64 %2
}

declare dso_local i64 @lepus_host_allocate(i64 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local void @lepus_drop(i64 noundef %0) local_unnamed_addr #1 {
  tail call void @lepus_host_drop(i64 noundef %0) #7
  ret void
}

declare dso_local void @lepus_host_drop(i64 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local i64 @lepus_load_i64(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca i64, align 8
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  store i64 0, ptr %2, align 8, !tbaa !13
  %3 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 8) #7
  %4 = call ptr @memcpy(ptr noundef nonnull %2, ptr noundef %3, i32 noundef 8) #7
  %5 = load i64, ptr %2, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret i64 %5
}

; Function Attrs: mustprogress nocallback nofree nosync nounwind willreturn memory(argmem: readwrite)
declare void @llvm.lifetime.start.p0(ptr captures(none)) #3

declare dso_local ptr @memcpy(ptr noundef, ptr noundef, i32 noundef) local_unnamed_addr #2

declare dso_local ptr @lepus_host_address(i64 noundef, i64 noundef) local_unnamed_addr #2

; Function Attrs: mustprogress nocallback nofree nosync nounwind willreturn memory(argmem: readwrite)
declare void @llvm.lifetime.end.p0(ptr captures(none)) #3

; Function Attrs: nounwind
define dso_local void @lepus_store_i64(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = alloca i64, align 8
  store i64 %1, ptr %3, align 8, !tbaa !13
  %4 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 8) #7
  %5 = call ptr @memcpy(ptr noundef %4, ptr noundef nonnull %3, i32 noundef 8) #7
  ret void
}

; Function Attrs: nounwind
define dso_local double @lepus_load_f64(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca i64, align 8
  %3 = alloca i64, align 8
  %4 = alloca double, align 8
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  store i64 0, ptr %2, align 8, !tbaa !13
  %5 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 8) #7
  %6 = call ptr @memcpy(ptr noundef nonnull %2, ptr noundef %5, i32 noundef 8) #7
  %7 = load i64, ptr %2, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  store i64 %7, ptr %3, align 8, !tbaa !13
  call void @llvm.lifetime.start.p0(ptr nonnull %4) #8
  store double 0.000000e+00, ptr %4, align 8, !tbaa !15
  %8 = call ptr @memcpy(ptr noundef nonnull %4, ptr noundef nonnull %3, i32 noundef 8) #7
  %9 = load double, ptr %4, align 8, !tbaa !15
  call void @llvm.lifetime.end.p0(ptr nonnull %4) #8
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  ret double %9
}

; Function Attrs: nounwind
define dso_local void @lepus_store_f64(i64 noundef %0, double noundef %1) local_unnamed_addr #1 {
  %3 = alloca i64, align 8
  %4 = alloca double, align 8
  %5 = alloca i64, align 8
  store double %1, ptr %4, align 8, !tbaa !15
  call void @llvm.lifetime.start.p0(ptr nonnull %5) #8
  store i64 0, ptr %5, align 8, !tbaa !13
  %6 = call ptr @memcpy(ptr noundef nonnull %5, ptr noundef nonnull %4, i32 noundef 8) #7
  %7 = load i64, ptr %5, align 8, !tbaa !13
  call void @llvm.lifetime.start.p0(ptr nonnull %3)
  store i64 %7, ptr %3, align 8, !tbaa !13
  %8 = call ptr @lepus_host_address(i64 noundef %0, i64 noundef 8) #7
  %9 = call ptr @memcpy(ptr noundef %8, ptr noundef nonnull %3, i32 noundef 8) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %3)
  call void @llvm.lifetime.end.p0(ptr nonnull %5) #8
  ret void
}

; Function Attrs: nounwind
define dso_local range(i64 0, 256) i64 @lepus_load_u8(i64 noundef %0) local_unnamed_addr #1 {
  %2 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 1) #7
  %3 = load i8, ptr %2, align 1, !tbaa !17
  %4 = zext i8 %3 to i64
  ret i64 %4
}

; Function Attrs: nounwind
define dso_local void @lepus_store_u8(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = trunc i64 %1 to i8
  %4 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 1) #7
  store i8 %3, ptr %4, align 1, !tbaa !17
  ret void
}

; Function Attrs: nounwind
define dso_local range(i64 -2147483648, 2147483648) i64 @lepus_load_i32(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca i32, align 4
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  store i32 0, ptr %2, align 4, !tbaa !18
  %3 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 4) #7
  %4 = call ptr @memcpy(ptr noundef nonnull %2, ptr noundef %3, i32 noundef 4) #7
  %5 = load i32, ptr %2, align 4, !tbaa !18
  %6 = sext i32 %5 to i64
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret i64 %6
}

; Function Attrs: nounwind
define dso_local void @lepus_store_i32(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = alloca i32, align 4
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  %4 = trunc i64 %1 to i32
  store i32 %4, ptr %3, align 4, !tbaa !18
  %5 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 4) #7
  %6 = call ptr @memcpy(ptr noundef %5, ptr noundef nonnull %3, i32 noundef 4) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  ret void
}

; Function Attrs: nounwind
define dso_local range(i64 -32768, 32768) i64 @lepus_load_i16(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca i16, align 2
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  store i16 0, ptr %2, align 2, !tbaa !19
  %3 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 2) #7
  %4 = call ptr @memcpy(ptr noundef nonnull %2, ptr noundef %3, i32 noundef 2) #7
  %5 = load i16, ptr %2, align 2, !tbaa !19
  %6 = sext i16 %5 to i64
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret i64 %6
}

; Function Attrs: nounwind
define dso_local void @lepus_store_i16(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = alloca i16, align 2
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  %4 = trunc i64 %1 to i16
  store i16 %4, ptr %3, align 2, !tbaa !19
  %5 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 2) #7
  %6 = call ptr @memcpy(ptr noundef %5, ptr noundef nonnull %3, i32 noundef 2) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  ret void
}

; Function Attrs: nounwind
define dso_local i64 @lepus_string_new(ptr noundef %0, i32 noundef %1) local_unnamed_addr #1 {
  %3 = alloca [4 x i64], align 8
  %4 = zext i32 %1 to i64
  %5 = icmp eq i32 %1, 0
  %6 = tail call i32 @llvm.umax.i32(i32 %1, i32 1)
  %7 = tail call ptr @malloc(i32 noundef %6) #7
  %8 = icmp eq ptr %7, null
  br i1 %8, label %9, label %14

9:                                                ; preds = %2
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.6) #7
  %10 = load ptr, ptr @stdout, align 4, !tbaa !10
  %11 = tail call i32 @fflush(ptr noundef %10) #7
  %12 = load ptr, ptr @stderr, align 4, !tbaa !10
  %13 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %12, ptr noundef nonnull @.str, ptr noundef nonnull @.str.6) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %14

14:                                               ; preds = %9, %2
  br i1 %5, label %17, label %15

15:                                               ; preds = %14
  %16 = tail call ptr @memcpy(ptr noundef %7, ptr noundef %0, i32 noundef %1) #7
  br label %17

17:                                               ; preds = %15, %14
  %18 = icmp ult i32 %1, 17
  %19 = select i1 %18, i32 49, i32 32
  %20 = zext nneg i32 %19 to i64
  %21 = tail call i64 @lepus_host_allocate(i64 noundef %20) #7
  br i1 %18, label %22, label %24

22:                                               ; preds = %17
  %23 = add nsw i64 %21, 32
  br label %28

24:                                               ; preds = %17
  %25 = add i32 %1, 1
  %26 = zext i32 %25 to i64
  %27 = tail call i64 @lepus_host_allocate(i64 noundef %26) #7
  br label %28

28:                                               ; preds = %24, %22
  %29 = phi i64 [ 16, %22 ], [ %4, %24 ]
  %30 = phi i64 [ %23, %22 ], [ %27, %24 ]
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  store i64 -1, ptr %3, align 8, !tbaa !13
  %31 = getelementptr inbounds nuw i8, ptr %3, i32 8
  store i64 %4, ptr %31, align 8, !tbaa !13
  %32 = getelementptr inbounds nuw i8, ptr %3, i32 16
  store i64 %29, ptr %32, align 8, !tbaa !13
  %33 = getelementptr inbounds nuw i8, ptr %3, i32 24
  store i64 %30, ptr %33, align 8, !tbaa !13
  %34 = tail call ptr @lepus_host_address(i64 noundef %21, i64 noundef 32) #7
  %35 = call ptr @memcpy(ptr noundef %34, ptr noundef nonnull %3, i32 noundef 32) #7
  br i1 %5, label %39, label %36

36:                                               ; preds = %28
  %37 = call ptr @lepus_host_address(i64 noundef %30, i64 noundef %4) #7
  %38 = call ptr @memcpy(ptr noundef %37, ptr noundef %7, i32 noundef %1) #7
  br label %39

39:                                               ; preds = %36, %28
  %40 = add nsw i64 %30, %4
  %41 = call ptr @lepus_host_address(i64 noundef %40, i64 noundef 1) #7
  store i8 0, ptr %41, align 1, !tbaa !17
  call void @free(ptr noundef %7) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  ret i64 %21
}

declare dso_local ptr @malloc(i32 noundef) local_unnamed_addr #2

declare dso_local void @free(ptr noundef) local_unnamed_addr #2

; Function Attrs: mustprogress nofree norecurse nosync nounwind willreturn memory(none)
define dso_local range(i32 0, 2) i32 @lepus_on_heap(i64 noundef %0) local_unnamed_addr #4 {
  %2 = load i64, ptr @lepus_data_size, align 8, !tbaa !13
  %3 = icmp sge i64 %0, %2
  %4 = zext i1 %3 to i32
  ret i32 %4
}

; Function Attrs: nounwind
define dso_local i64 @lepus_string_length(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca i64, align 8
  %3 = alloca i64, align 8
  %4 = icmp eq i64 %0, 0
  br i1 %4, label %22, label %5

5:                                                ; preds = %1
  %6 = load i64, ptr @lepus_data_size, align 8, !tbaa !13
  %7 = icmp slt i64 %0, %6
  br i1 %7, label %8, label %12

8:                                                ; preds = %5
  %9 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 1) #7
  %10 = tail call i32 @strlen(ptr noundef %9) #7
  %11 = zext i32 %10 to i64
  br label %22

12:                                               ; preds = %5
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  store i64 0, ptr %3, align 8, !tbaa !13
  %13 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 8) #7
  %14 = call ptr @memcpy(ptr noundef nonnull %3, ptr noundef %13, i32 noundef 8) #7
  %15 = load i64, ptr %3, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  %16 = icmp eq i64 %15, -1
  br i1 %16, label %17, label %22

17:                                               ; preds = %12
  %18 = add nsw i64 %0, 8
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  store i64 0, ptr %2, align 8, !tbaa !13
  %19 = call ptr @lepus_host_address(i64 noundef %18, i64 noundef 8) #7
  %20 = call ptr @memcpy(ptr noundef nonnull %2, ptr noundef %19, i32 noundef 8) #7
  %21 = load i64, ptr %2, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  br label %22

22:                                               ; preds = %17, %12, %1, %8
  %23 = phi i64 [ %11, %8 ], [ 0, %1 ], [ %21, %17 ], [ %15, %12 ]
  ret i64 %23
}

declare dso_local i32 @strlen(ptr noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local ptr @lepus_string_bytes(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca i64, align 8
  %3 = alloca i64, align 8
  %4 = load i64, ptr @lepus_data_size, align 8, !tbaa !13
  %5 = icmp slt i64 %0, %4
  br i1 %5, label %18, label %6

6:                                                ; preds = %1
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  store i64 0, ptr %3, align 8, !tbaa !13
  %7 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 8) #7
  %8 = call ptr @memcpy(ptr noundef nonnull %3, ptr noundef %7, i32 noundef 8) #7
  %9 = load i64, ptr %3, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  %10 = icmp eq i64 %9, -1
  br i1 %10, label %11, label %16

11:                                               ; preds = %6
  %12 = add nsw i64 %0, 24
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  store i64 0, ptr %2, align 8, !tbaa !13
  %13 = call ptr @lepus_host_address(i64 noundef %12, i64 noundef 8) #7
  %14 = call ptr @memcpy(ptr noundef nonnull %2, ptr noundef %13, i32 noundef 8) #7
  %15 = load i64, ptr %2, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  br label %18

16:                                               ; preds = %6
  %17 = add nsw i64 %0, 8
  br label %18

18:                                               ; preds = %1, %11, %16
  %19 = phi i64 [ %17, %16 ], [ %15, %11 ], [ %0, %1 ]
  %20 = call ptr @lepus_host_address(i64 noundef %19, i64 noundef 0) #7
  ret ptr %20
}

; Function Attrs: nounwind
define dso_local i64 @lepus_string_literal(i64 noundef %0) local_unnamed_addr #1 {
  %2 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 1) #7
  %3 = tail call i32 @strlen(ptr noundef %2) #7
  %4 = tail call i64 @lepus_string_new(ptr noundef %2, i32 noundef %3) #9
  ret i64 %4
}

; Function Attrs: nounwind
define dso_local i64 @lepus_string_copy(i64 noundef %0) local_unnamed_addr #1 {
  %2 = icmp eq i64 %0, 0
  br i1 %2, label %8, label %3

3:                                                ; preds = %1
  %4 = tail call ptr @lepus_string_bytes(i64 noundef %0) #9
  %5 = tail call i64 @lepus_string_length(i64 noundef %0) #9
  %6 = trunc i64 %5 to i32
  %7 = tail call i64 @lepus_string_new(ptr noundef %4, i32 noundef %6) #9
  br label %8

8:                                                ; preds = %1, %3
  %9 = phi i64 [ %7, %3 ], [ 0, %1 ]
  ret i64 %9
}

; Function Attrs: nounwind
define dso_local void @lepus_string_drop(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca i64, align 8
  %3 = alloca i64, align 8
  %4 = icmp eq i64 %0, 0
  %5 = load i64, ptr @lepus_data_size, align 8
  %6 = icmp slt i64 %0, %5
  %7 = select i1 %4, i1 true, i1 %6
  br i1 %7, label %21, label %8

8:                                                ; preds = %1
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  store i64 0, ptr %3, align 8, !tbaa !13
  %9 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef 8) #7
  %10 = call ptr @memcpy(ptr noundef nonnull %3, ptr noundef %9, i32 noundef 8) #7
  %11 = load i64, ptr %3, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  %12 = icmp eq i64 %11, -1
  br i1 %12, label %13, label %21

13:                                               ; preds = %8
  %14 = add nsw i64 %0, 24
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  store i64 0, ptr %2, align 8, !tbaa !13
  %15 = call ptr @lepus_host_address(i64 noundef %14, i64 noundef 8) #7
  %16 = call ptr @memcpy(ptr noundef nonnull %2, ptr noundef %15, i32 noundef 8) #7
  %17 = load i64, ptr %2, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  %18 = add nsw i64 %0, 32
  %19 = icmp eq i64 %17, %18
  br i1 %19, label %21, label %20

20:                                               ; preds = %13
  call void @lepus_host_drop(i64 noundef %17) #7
  br label %21

21:                                               ; preds = %13, %20, %8, %1
  call void @lepus_host_drop(i64 noundef %0) #7
  ret void
}

; Function Attrs: nounwind
define dso_local range(i64 -9223372036854775800, -9223372036854775808) i64 @lepus_new_array(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = alloca i64, align 8
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  %4 = tail call i64 @llvm.smax.i64(i64 %0, i64 0)
  store i64 %4, ptr %3, align 8, !tbaa !13
  %5 = mul i64 %4, %1
  %6 = add i64 %5, 8
  %7 = tail call i64 @lepus_host_allocate(i64 noundef %6) #7
  %8 = tail call ptr @lepus_host_address(i64 noundef %7, i64 noundef 8) #7
  %9 = call ptr @memcpy(ptr noundef %8, ptr noundef nonnull %3, i32 noundef 8) #7
  %10 = add nsw i64 %7, 8
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  ret i64 %10
}

; Function Attrs: nounwind
define dso_local void @lepus_bounds(i64 noundef %0, i64 noundef %1, ptr noundef %2) local_unnamed_addr #1 {
  %4 = alloca [128 x i8], align 1
  %5 = icmp sgt i64 %0, -1
  %6 = icmp slt i64 %0, %1
  %7 = and i1 %5, %6
  br i1 %7, label %14, label %8

8:                                                ; preds = %3
  call void @llvm.lifetime.start.p0(ptr nonnull %4) #8
  %9 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %4, i32 noundef 128, ptr noundef nonnull @.str.7, ptr noundef %2, i64 noundef %0, i64 noundef %1) #7
  call void @lepus_host_raise_callback_error(ptr noundef nonnull %4) #7
  %10 = load ptr, ptr @stdout, align 4, !tbaa !10
  %11 = call i32 @fflush(ptr noundef %10) #7
  %12 = load ptr, ptr @stderr, align 4, !tbaa !10
  %13 = call i32 (ptr, ptr, ...) @fprintf(ptr noundef %12, ptr noundef nonnull @.str, ptr noundef nonnull %4) #7
  call void @lepus_host_trace() #7
  call void @exit(i32 noundef 1) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %4) #8
  br label %14

14:                                               ; preds = %3, %8
  ret void
}

declare dso_local i32 @snprintf(ptr noundef, i32 noundef, ptr noundef, ...) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local void @lepus_null(i64 noundef %0, ptr noundef %1) local_unnamed_addr #1 {
  %3 = alloca [128 x i8], align 1
  %4 = icmp eq i64 %0, 0
  br i1 %4, label %5, label %11

5:                                                ; preds = %2
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  %6 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %3, i32 noundef 128, ptr noundef nonnull @.str.8, ptr noundef %1) #7
  call void @lepus_host_raise_callback_error(ptr noundef nonnull %3) #7
  %7 = load ptr, ptr @stdout, align 4, !tbaa !10
  %8 = call i32 @fflush(ptr noundef %7) #7
  %9 = load ptr, ptr @stderr, align 4, !tbaa !10
  %10 = call i32 (ptr, ptr, ...) @fprintf(ptr noundef %9, ptr noundef nonnull @.str, ptr noundef nonnull %3) #7
  call void @lepus_host_trace() #7
  call void @exit(i32 noundef 1) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  br label %11

11:                                               ; preds = %5, %2
  ret void
}

; Function Attrs: mustprogress nofree norecurse nosync nounwind willreturn memory(write, argmem: none, inaccessiblemem: none, target_mem: none)
define dso_local void @lepus_fmt_begin(i64 noundef %0) local_unnamed_addr #5 {
  store i64 %0, ptr @lepus_fmt_at, align 8, !tbaa !13
  store i32 0, ptr @lepus_fmt_pos, align 4, !tbaa !18
  ret void
}

; Function Attrs: nounwind
define dso_local range(i32 0, 256) i32 @lepus_fmt_scan(ptr nofree noundef writeonly captures(none) %0, i32 noundef %1) local_unnamed_addr #1 {
  %3 = load i64, ptr @lepus_fmt_at, align 8, !tbaa !13
  %4 = tail call ptr @lepus_string_bytes(i64 noundef %3) #9
  %5 = load i32, ptr @lepus_fmt_pos, align 4, !tbaa !18
  br label %6

6:                                                ; preds = %14, %2
  %7 = phi i32 [ %5, %2 ], [ %15, %14 ]
  %8 = getelementptr inbounds nuw i8, ptr %4, i32 %7
  %9 = load i8, ptr %8, align 1, !tbaa !17
  switch i8 %9, label %14 [
    i8 0, label %16
    i8 37, label %16
    i8 123, label %10
  ]

10:                                               ; preds = %6
  %11 = getelementptr i8, ptr %8, i32 1
  %12 = load i8, ptr %11, align 1, !tbaa !17
  %13 = icmp eq i8 %12, 125
  br i1 %13, label %16, label %14

14:                                               ; preds = %6, %10
  %15 = add i32 %7, 1
  br label %6, !llvm.loop !21

16:                                               ; preds = %6, %6, %10
  %17 = icmp ugt i32 %7, %5
  br i1 %17, label %18, label %23

18:                                               ; preds = %16
  %19 = getelementptr inbounds nuw i8, ptr %4, i32 %5
  %20 = sub nuw i32 %7, %5
  %21 = load ptr, ptr @stdout, align 4, !tbaa !10
  %22 = tail call i32 @fwrite(ptr noundef %19, i32 noundef 1, i32 noundef %20, ptr noundef %21) #7
  store i32 %7, ptr @lepus_fmt_pos, align 4, !tbaa !18
  br label %23

23:                                               ; preds = %18, %16
  %24 = load i8, ptr %8, align 1, !tbaa !17
  switch i8 %24, label %69 [
    i8 0, label %25
    i8 123, label %26
  ]

25:                                               ; preds = %23
  store i8 0, ptr %0, align 1, !tbaa !17
  br label %127

26:                                               ; preds = %23
  %27 = add i32 %7, 1
  br label %28

28:                                               ; preds = %32, %26
  %29 = phi i32 [ %27, %26 ], [ %33, %32 ]
  %30 = getelementptr inbounds nuw i8, ptr %4, i32 %29
  %31 = load i8, ptr %30, align 1, !tbaa !17
  switch i8 %31, label %32 [
    i8 0, label %34
    i8 125, label %34
  ]

32:                                               ; preds = %28
  %33 = add i32 %29, 1
  br label %28, !llvm.loop !24

34:                                               ; preds = %28, %28
  %35 = getelementptr inbounds nuw i8, ptr %4, i32 %29
  %36 = icmp eq i8 %31, 125
  %37 = zext i1 %36 to i32
  %38 = add i32 %29, %37
  store i32 %38, ptr @lepus_fmt_pos, align 4, !tbaa !18
  store i8 37, ptr %0, align 1, !tbaa !17
  %39 = getelementptr inbounds nuw i8, ptr %0, i32 1
  store i8 0, ptr %39, align 1, !tbaa !17
  %40 = getelementptr inbounds nuw i8, ptr %4, i32 %27
  %41 = load i8, ptr %40, align 1, !tbaa !17
  %42 = icmp eq i8 %41, 58
  %43 = add i32 %7, 2
  %44 = select i1 %42, i32 %43, i32 %27
  %45 = icmp ugt i32 %29, %44
  br i1 %45, label %46, label %127

46:                                               ; preds = %34
  %47 = add i32 %44, 1
  %48 = icmp ult i32 %47, %29
  %49 = icmp ugt i32 %1, 3
  %50 = and i1 %48, %49
  br i1 %50, label %56, label %51

51:                                               ; preds = %56, %46
  %52 = phi i32 [ 1, %46 ], [ %62, %56 ]
  %53 = getelementptr inbounds nuw i8, ptr %0, i32 %52
  store i8 0, ptr %53, align 1, !tbaa !17
  %54 = getelementptr i8, ptr %35, i32 -1
  %55 = load i8, ptr %54, align 1, !tbaa !17
  br label %127

56:                                               ; preds = %46, %56
  %57 = phi i32 [ %64, %56 ], [ %47, %46 ]
  %58 = phi i32 [ %57, %56 ], [ %44, %46 ]
  %59 = phi i32 [ %62, %56 ], [ 1, %46 ]
  %60 = getelementptr inbounds nuw i8, ptr %4, i32 %58
  %61 = load i8, ptr %60, align 1, !tbaa !17
  %62 = add nuw i32 %59, 1
  %63 = getelementptr inbounds nuw i8, ptr %0, i32 %59
  store i8 %61, ptr %63, align 1, !tbaa !17
  %64 = add nuw i32 %57, 1
  %65 = icmp ult i32 %64, %29
  %66 = add nuw i32 %59, 3
  %67 = icmp ult i32 %66, %1
  %68 = and i1 %65, %67
  br i1 %68, label %56, label %51, !llvm.loop !25

69:                                               ; preds = %23
  %70 = add i32 %7, 1
  %71 = getelementptr inbounds nuw i8, ptr %4, i32 %70
  %72 = load i8, ptr %71, align 1, !tbaa !17
  %73 = icmp eq i8 %72, 37
  br i1 %73, label %74, label %78

74:                                               ; preds = %69
  %75 = load ptr, ptr @stdout, align 4, !tbaa !10
  %76 = tail call i32 @fputc(i32 noundef 37, ptr noundef %75) #7
  %77 = add i32 %7, 2
  store i32 %77, ptr @lepus_fmt_pos, align 4, !tbaa !18
  store i8 0, ptr %0, align 1, !tbaa !17
  br label %127

78:                                               ; preds = %69
  store i8 37, ptr %0, align 1, !tbaa !17
  %79 = getelementptr inbounds nuw i8, ptr %4, i32 %70
  %80 = load i8, ptr %79, align 1, !tbaa !17
  %81 = icmp eq i8 %80, 0
  br i1 %81, label %101, label %82

82:                                               ; preds = %78, %93
  %83 = phi i8 [ %99, %93 ], [ %80, %78 ]
  %84 = phi ptr [ %98, %93 ], [ %79, %78 ]
  %85 = phi i32 [ %96, %93 ], [ 1, %78 ]
  %86 = phi i32 [ %94, %93 ], [ %70, %78 ]
  %87 = zext i8 %83 to i32
  %88 = tail call ptr @strchr(ptr noundef nonnull @.str.9, i32 noundef %87) #7
  %89 = icmp ne ptr %88, null
  %90 = add nuw i32 %85, 2
  %91 = icmp ult i32 %90, %1
  %92 = select i1 %89, i1 %91, i1 false
  br i1 %92, label %93, label %101

93:                                               ; preds = %82
  %94 = add i32 %86, 1
  %95 = load i8, ptr %84, align 1, !tbaa !17
  %96 = add nuw i32 %85, 1
  %97 = getelementptr inbounds nuw i8, ptr %0, i32 %85
  store i8 %95, ptr %97, align 1, !tbaa !17
  %98 = getelementptr inbounds nuw i8, ptr %4, i32 %94
  %99 = load i8, ptr %98, align 1, !tbaa !17
  %100 = icmp eq i8 %99, 0
  br i1 %100, label %101, label %82, !llvm.loop !26

101:                                              ; preds = %93, %82, %78
  %102 = phi i32 [ %70, %78 ], [ %94, %93 ], [ %86, %82 ]
  %103 = phi i32 [ 1, %78 ], [ %96, %93 ], [ %85, %82 ]
  %104 = getelementptr inbounds nuw i8, ptr %4, i32 %102
  %105 = load i8, ptr %104, align 1, !tbaa !17
  %106 = icmp eq i8 %105, 0
  br i1 %106, label %118, label %107

107:                                              ; preds = %101, %113
  %108 = phi i8 [ %116, %113 ], [ %105, %101 ]
  %109 = phi i32 [ %114, %113 ], [ %102, %101 ]
  %110 = zext i8 %108 to i32
  %111 = tail call ptr @strchr(ptr noundef nonnull @.str.10, i32 noundef %110) #7
  %112 = icmp eq ptr %111, null
  br i1 %112, label %118, label %113

113:                                              ; preds = %107
  %114 = add i32 %109, 1
  %115 = getelementptr inbounds nuw i8, ptr %4, i32 %114
  %116 = load i8, ptr %115, align 1, !tbaa !17
  %117 = icmp eq i8 %116, 0
  br i1 %117, label %118, label %107, !llvm.loop !27

118:                                              ; preds = %107, %113, %101
  %119 = phi i32 [ %102, %101 ], [ %109, %107 ], [ %114, %113 ]
  %120 = getelementptr inbounds nuw i8, ptr %4, i32 %119
  %121 = getelementptr inbounds nuw i8, ptr %0, i32 %103
  store i8 0, ptr %121, align 1, !tbaa !17
  %122 = load i8, ptr %120, align 1, !tbaa !17
  %123 = icmp eq i8 %122, 0
  br i1 %123, label %124, label %125

124:                                              ; preds = %118
  store i32 %119, ptr @lepus_fmt_pos, align 4, !tbaa !18
  br label %127

125:                                              ; preds = %118
  %126 = add i32 %119, 1
  store i32 %126, ptr @lepus_fmt_pos, align 4, !tbaa !18
  br label %127

127:                                              ; preds = %74, %125, %124, %51, %34, %25
  %128 = phi i8 [ 0, %25 ], [ 63, %34 ], [ %55, %51 ], [ 37, %74 ], [ 0, %124 ], [ %122, %125 ]
  %129 = zext i8 %128 to i32
  ret i32 %129
}

declare dso_local i32 @fwrite(ptr noundef, i32 noundef, i32 noundef, ptr noundef) local_unnamed_addr #2

declare dso_local i32 @fputc(i32 noundef, ptr noundef) local_unnamed_addr #2

declare dso_local ptr @strchr(ptr noundef, i32 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local void @lepus_fmt_emit(i32 noundef %0, ptr noundef %1, i64 noundef %2, i32 noundef %3) local_unnamed_addr #1 {
  %5 = alloca i64, align 8
  %6 = alloca [64 x i8], align 1
  %7 = alloca [40 x i8], align 1
  %8 = alloca double, align 8
  store i64 %2, ptr %5, align 8, !tbaa !13
  call void @llvm.lifetime.start.p0(ptr nonnull %6) #8
  call void @llvm.lifetime.start.p0(ptr nonnull %7) #8
  switch i32 %0, label %27 [
    i32 115, label %9
    i32 99, label %19
    i32 63, label %24
  ]

9:                                                ; preds = %4
  %10 = icmp eq i64 %2, 0
  br i1 %10, label %54, label %11

11:                                               ; preds = %9
  %12 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %6, i32 noundef 64, ptr noundef nonnull @.str.11, ptr noundef %1) #7
  %13 = load i64, ptr %5, align 8, !tbaa !13
  %14 = call i64 @lepus_string_length(i64 noundef %13) #9
  %15 = trunc i64 %14 to i32
  %16 = load i64, ptr %5, align 8, !tbaa !13
  %17 = call ptr @lepus_string_bytes(i64 noundef %16) #9
  %18 = call i32 (ptr, ...) @printf(ptr noundef nonnull %6, i32 noundef %15, ptr noundef %17) #7
  br label %54

19:                                               ; preds = %4
  %20 = trunc i64 %2 to i32
  %21 = and i32 %20, 255
  %22 = load ptr, ptr @stdout, align 4, !tbaa !10
  %23 = tail call i32 @fputc(i32 noundef %21, ptr noundef %22) #7
  br label %54

24:                                               ; preds = %4
  %25 = icmp eq i32 %3, 0
  %26 = select i1 %25, i32 100, i32 103
  br label %27

27:                                               ; preds = %4, %24
  %28 = phi i32 [ %26, %24 ], [ %0, %4 ]
  %29 = tail call ptr @strchr(ptr noundef nonnull @.str.12, i32 noundef %28) #7
  %30 = icmp eq ptr %29, null
  br i1 %30, label %45, label %31

31:                                               ; preds = %27
  call void @llvm.lifetime.start.p0(ptr nonnull %8) #8
  store double 0.000000e+00, ptr %8, align 8, !tbaa !15
  %32 = call ptr @memcpy(ptr noundef nonnull %8, ptr noundef nonnull %5, i32 noundef 8) #7
  %33 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %7, i32 noundef 40, ptr noundef nonnull @.str.13, ptr noundef %1) #7
  %34 = call ptr @strchr(ptr noundef nonnull %7, i32 noundef 46) #7
  %35 = icmp eq ptr %34, null
  br i1 %35, label %36, label %40

36:                                               ; preds = %31
  %37 = call i32 @strlen(ptr noundef nonnull %7) #7
  %38 = sub i32 39, %37
  %39 = call ptr @strncat(ptr noundef nonnull %7, ptr noundef nonnull @.str.14, i32 noundef %38) #7
  br label %40

40:                                               ; preds = %36, %31
  %41 = and i32 %28, 255
  %42 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %6, i32 noundef 64, ptr noundef nonnull @.str.15, ptr noundef nonnull %7, i32 noundef %41) #7
  %43 = load double, ptr %8, align 8, !tbaa !15
  %44 = call i32 (ptr, ...) @printf(ptr noundef nonnull %6, double noundef %43) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %8) #8
  br label %54

45:                                               ; preds = %27
  switch i32 %28, label %50 [
    i32 120, label %46
    i32 117, label %46
    i32 111, label %46
    i32 88, label %46
  ]

46:                                               ; preds = %45, %45, %45, %45
  %47 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %6, i32 noundef 64, ptr noundef nonnull @.str.16, ptr noundef %1, i32 noundef %28) #7
  %48 = load i64, ptr %5, align 8, !tbaa !13
  %49 = call i32 (ptr, ...) @printf(ptr noundef nonnull %6, i64 noundef %48) #7
  br label %54

50:                                               ; preds = %45
  %51 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %6, i32 noundef 64, ptr noundef nonnull @.str.17, ptr noundef %1) #7
  %52 = load i64, ptr %5, align 8, !tbaa !13
  %53 = call i32 (ptr, ...) @printf(ptr noundef nonnull %6, i64 noundef %52) #7
  br label %54

54:                                               ; preds = %9, %50, %46, %40, %19, %11
  call void @llvm.lifetime.end.p0(ptr nonnull %7) #8
  call void @llvm.lifetime.end.p0(ptr nonnull %6) #8
  ret void
}

declare dso_local i32 @printf(ptr noundef, ...) local_unnamed_addr #2

declare dso_local ptr @strncat(ptr noundef, ptr noundef, i32 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local void @lepus_fmt_int(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca [32 x i8], align 1
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  %3 = call i32 @lepus_fmt_scan(ptr noundef nonnull %2, i32 noundef 32) #9
  %4 = trunc nuw i32 %3 to i8
  switch i8 %4, label %5 [
    i8 37, label %6
    i8 0, label %6
  ]

5:                                                ; preds = %1
  call void @lepus_fmt_emit(i32 noundef %3, ptr noundef nonnull %2, i64 noundef %0, i32 noundef 0) #9
  br label %6

6:                                                ; preds = %1, %1, %5
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_fmt_uint(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca [32 x i8], align 1
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  %3 = call i32 @lepus_fmt_scan(ptr noundef nonnull %2, i32 noundef 32) #9
  %4 = trunc nuw i32 %3 to i8
  switch i8 %4, label %5 [
    i8 37, label %6
    i8 0, label %6
  ]

5:                                                ; preds = %1
  call void @lepus_fmt_emit(i32 noundef %3, ptr noundef nonnull %2, i64 noundef %0, i32 noundef 0) #9
  br label %6

6:                                                ; preds = %1, %1, %5
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_fmt_char(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca [32 x i8], align 1
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  %3 = call i32 @lepus_fmt_scan(ptr noundef nonnull %2, i32 noundef 32) #9
  %4 = trunc nuw i32 %3 to i8
  switch i8 %4, label %5 [
    i8 37, label %6
    i8 0, label %6
  ]

5:                                                ; preds = %1
  call void @lepus_fmt_emit(i32 noundef %3, ptr noundef nonnull %2, i64 noundef %0, i32 noundef 0) #9
  br label %6

6:                                                ; preds = %1, %1, %5
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_fmt_double(double noundef %0) local_unnamed_addr #1 {
  %2 = alloca double, align 8
  %3 = alloca [32 x i8], align 1
  %4 = alloca i64, align 8
  store double %0, ptr %2, align 8, !tbaa !15
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  call void @llvm.lifetime.start.p0(ptr nonnull %4) #8
  store i64 0, ptr %4, align 8, !tbaa !13
  %5 = call i32 @lepus_fmt_scan(ptr noundef nonnull %3, i32 noundef 32) #9
  %6 = trunc nuw i32 %5 to i8
  switch i8 %6, label %7 [
    i8 37, label %10
    i8 0, label %10
  ]

7:                                                ; preds = %1
  %8 = call ptr @memcpy(ptr noundef nonnull %4, ptr noundef nonnull %2, i32 noundef 8) #7
  %9 = load i64, ptr %4, align 8, !tbaa !13
  call void @lepus_fmt_emit(i32 noundef %5, ptr noundef nonnull %3, i64 noundef %9, i32 noundef 1) #9
  br label %10

10:                                               ; preds = %1, %1, %7
  call void @llvm.lifetime.end.p0(ptr nonnull %4) #8
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_fmt_string(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca [32 x i8], align 1
  %3 = alloca [48 x i8], align 1
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  %4 = call i32 @lepus_fmt_scan(ptr noundef nonnull %2, i32 noundef 32) #9
  %5 = icmp eq i64 %0, 0
  br i1 %5, label %14, label %6

6:                                                ; preds = %1
  %7 = trunc nuw i32 %4 to i8
  switch i8 %7, label %8 [
    i8 37, label %14
    i8 0, label %14
  ]

8:                                                ; preds = %6
  %9 = tail call ptr @lepus_string_bytes(i64 noundef %0) #9
  %10 = tail call i64 @lepus_string_length(i64 noundef %0) #9
  %11 = trunc i64 %10 to i32
  %12 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %3, i32 noundef 48, ptr noundef nonnull @.str.11, ptr noundef nonnull %2) #7
  %13 = call i32 (ptr, ...) @printf(ptr noundef nonnull %3, i32 noundef %11, ptr noundef %9) #7
  br label %14

14:                                               ; preds = %1, %6, %6, %8
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_fmt_finish() local_unnamed_addr #1 {
  %1 = load i64, ptr @lepus_fmt_at, align 8, !tbaa !13
  %2 = tail call ptr @lepus_string_bytes(i64 noundef %1) #9
  %3 = load i32, ptr @lepus_fmt_pos, align 4, !tbaa !18
  br label %4

4:                                                ; preds = %12, %0
  %5 = phi i32 [ %3, %0 ], [ %17, %12 ]
  %6 = getelementptr inbounds nuw i8, ptr %2, i32 %5
  %7 = load i8, ptr %6, align 1, !tbaa !17
  switch i8 %7, label %18 [
    i8 0, label %20
    i8 37, label %8
  ]

8:                                                ; preds = %4
  %9 = getelementptr i8, ptr %6, i32 1
  %10 = load i8, ptr %9, align 1, !tbaa !17
  %11 = icmp eq i8 %10, 37
  br i1 %11, label %12, label %18

12:                                               ; preds = %8, %18
  %13 = phi i32 [ %19, %18 ], [ 37, %8 ]
  %14 = phi i32 [ 1, %18 ], [ 2, %8 ]
  %15 = load ptr, ptr @stdout, align 4, !tbaa !10
  %16 = tail call i32 @fputc(i32 noundef %13, ptr noundef %15) #7
  %17 = add i32 %5, %14
  br label %4, !llvm.loop !28

18:                                               ; preds = %4, %8
  %19 = zext i8 %7 to i32
  br label %12

20:                                               ; preds = %4
  store i32 %5, ptr @lepus_fmt_pos, align 4, !tbaa !18
  ret void
}

; Function Attrs: nounwind
define dso_local range(i64 -1, 2) i64 @lepus_string_cmp(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = icmp eq i64 %0, 0
  br i1 %3, label %7, label %4

4:                                                ; preds = %2
  %5 = tail call i64 @lepus_string_length(i64 noundef %0) #9
  %6 = trunc i64 %5 to i32
  br label %7

7:                                                ; preds = %2, %4
  %8 = phi i32 [ %6, %4 ], [ 0, %2 ]
  %9 = icmp eq i64 %1, 0
  br i1 %9, label %13, label %10

10:                                               ; preds = %7
  %11 = tail call i64 @lepus_string_length(i64 noundef %1) #9
  %12 = trunc i64 %11 to i32
  br label %13

13:                                               ; preds = %7, %10
  %14 = phi i32 [ %12, %10 ], [ 0, %7 ]
  %15 = tail call i32 @llvm.umin.i32(i32 %8, i32 %14)
  %16 = icmp eq i32 %15, 0
  br i1 %16, label %21, label %17

17:                                               ; preds = %13
  %18 = tail call ptr @lepus_string_bytes(i64 noundef %0) #9
  %19 = tail call ptr @lepus_string_bytes(i64 noundef %1) #9
  %20 = tail call i32 @memcmp(ptr noundef %18, ptr noundef %19, i32 noundef %15) #7
  br label %21

21:                                               ; preds = %13, %17
  %22 = phi i32 [ %20, %17 ], [ 0, %13 ]
  %23 = icmp eq i32 %22, 0
  %24 = icmp sgt i32 %22, -1
  %25 = select i1 %24, i32 1, i32 -1
  %26 = tail call i32 @llvm.ucmp.i32.i32(i32 %8, i32 %14)
  %27 = select i1 %23, i32 %26, i32 %25
  %28 = sext i32 %27 to i64
  ret i64 %28
}

declare dso_local i32 @memcmp(ptr noundef, ptr noundef, i32 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local i64 @lepus_string_sub(i64 noundef %0, i64 noundef %1, i64 noundef %2) local_unnamed_addr #1 {
  %4 = icmp eq i64 %0, 0
  br i1 %4, label %5, label %7

5:                                                ; preds = %3
  %6 = tail call i64 @lepus_string_new(ptr noundef nonnull @.str.18, i32 noundef 0) #9
  br label %20

7:                                                ; preds = %3
  %8 = tail call i64 @lepus_string_length(i64 noundef %0) #9
  %9 = tail call i64 @llvm.smax.i64(i64 %1, i64 0)
  %10 = tail call i64 @llvm.smax.i64(i64 %2, i64 0)
  %11 = tail call i64 @llvm.smin.i64(i64 %9, i64 %8)
  %12 = sub nsw i64 %8, %11
  %13 = icmp sgt i64 %2, %12
  %14 = select i1 %13, i64 %12, i64 %10
  %15 = trunc i64 %14 to i32
  %16 = tail call ptr @lepus_string_bytes(i64 noundef %0) #9
  %17 = trunc i64 %11 to i32
  %18 = getelementptr inbounds i8, ptr %16, i32 %17
  %19 = tail call i64 @lepus_string_new(ptr noundef %18, i32 noundef %15) #9
  br label %20

20:                                               ; preds = %7, %5
  %21 = phi i64 [ %6, %5 ], [ %19, %7 ]
  ret i64 %21
}

; Function Attrs: nounwind
define dso_local i64 @lepus_string_pos(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = icmp eq i64 %0, 0
  %4 = icmp eq i64 %1, 0
  %5 = or i1 %3, %4
  br i1 %5, label %26, label %6

6:                                                ; preds = %2
  %7 = tail call i64 @lepus_string_length(i64 noundef %0) #9
  %8 = tail call i64 @lepus_string_length(i64 noundef %1) #9
  %9 = icmp eq i64 %8, 0
  br i1 %9, label %26, label %10

10:                                               ; preds = %6
  %11 = icmp sgt i64 %8, %7
  br i1 %11, label %26, label %12

12:                                               ; preds = %10
  %13 = trunc i64 %8 to i32
  br label %14

14:                                               ; preds = %12, %22
  %15 = phi i64 [ 0, %12 ], [ %23, %22 ]
  %16 = tail call ptr @lepus_string_bytes(i64 noundef %0) #9
  %17 = trunc i64 %15 to i32
  %18 = getelementptr inbounds i8, ptr %16, i32 %17
  %19 = tail call ptr @lepus_string_bytes(i64 noundef %1) #9
  %20 = tail call i32 @memcmp(ptr noundef %18, ptr noundef %19, i32 noundef %13) #7
  %21 = icmp eq i32 %20, 0
  br i1 %21, label %26, label %22

22:                                               ; preds = %14
  %23 = add nuw nsw i64 %15, 1
  %24 = add nsw i64 %23, %8
  %25 = icmp sgt i64 %24, %7
  br i1 %25, label %26, label %14, !llvm.loop !29

26:                                               ; preds = %14, %22, %10, %6, %2
  %27 = phi i64 [ -1, %2 ], [ 0, %6 ], [ -1, %10 ], [ -1, %22 ], [ %15, %14 ]
  ret i64 %27
}

; Function Attrs: nounwind
define dso_local i64 @lepus_read_line() local_unnamed_addr #1 {
  %1 = tail call ptr @malloc(i32 noundef 256) #7
  %2 = icmp eq ptr %1, null
  br i1 %2, label %3, label %8

3:                                                ; preds = %0
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.19) #7
  %4 = load ptr, ptr @stdout, align 4, !tbaa !10
  %5 = tail call i32 @fflush(ptr noundef %4) #7
  %6 = load ptr, ptr @stderr, align 4, !tbaa !10
  %7 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %6, ptr noundef nonnull @.str, ptr noundef nonnull @.str.19) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %8

8:                                                ; preds = %3, %0
  br label %9

9:                                                ; preds = %8, %38
  %10 = phi ptr [ %39, %38 ], [ %1, %8 ]
  %11 = phi i32 [ %42, %38 ], [ 0, %8 ]
  %12 = phi i32 [ %40, %38 ], [ 256, %8 ]
  %13 = load ptr, ptr @stdin, align 4, !tbaa !10
  %14 = tail call i32 @fgetc(ptr noundef %13) #7
  switch i32 %14, label %20 [
    i32 -1, label %44
    i32 10, label %44
    i32 0, label %15
  ]

15:                                               ; preds = %9
  tail call void @free(ptr noundef %10) #7
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.20) #7
  %16 = load ptr, ptr @stdout, align 4, !tbaa !10
  %17 = tail call i32 @fflush(ptr noundef %16) #7
  %18 = load ptr, ptr @stderr, align 4, !tbaa !10
  %19 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %18, ptr noundef nonnull @.str, ptr noundef nonnull @.str.20) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %20

20:                                               ; preds = %9, %15
  %21 = icmp eq i32 %11, %12
  br i1 %21, label %22, label %38

22:                                               ; preds = %20
  %23 = icmp slt i32 %12, 0
  br i1 %23, label %24, label %29

24:                                               ; preds = %22
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.21) #7
  %25 = load ptr, ptr @stdout, align 4, !tbaa !10
  %26 = tail call i32 @fflush(ptr noundef %25) #7
  %27 = load ptr, ptr @stderr, align 4, !tbaa !10
  %28 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %27, ptr noundef nonnull @.str, ptr noundef nonnull @.str.21) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %29

29:                                               ; preds = %24, %22
  %30 = shl i32 %12, 1
  %31 = tail call ptr @realloc(ptr noundef %10, i32 noundef %30) #7
  %32 = icmp eq ptr %31, null
  br i1 %32, label %33, label %38

33:                                               ; preds = %29
  tail call void @free(ptr noundef %10) #7
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.19) #7
  %34 = load ptr, ptr @stdout, align 4, !tbaa !10
  %35 = tail call i32 @fflush(ptr noundef %34) #7
  %36 = load ptr, ptr @stderr, align 4, !tbaa !10
  %37 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %36, ptr noundef nonnull @.str, ptr noundef nonnull @.str.19) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  unreachable

38:                                               ; preds = %29, %20
  %39 = phi ptr [ %10, %20 ], [ %31, %29 ]
  %40 = phi i32 [ %12, %20 ], [ %30, %29 ]
  %41 = trunc i32 %14 to i8
  %42 = add i32 %11, 1
  %43 = getelementptr inbounds nuw i8, ptr %39, i32 %11
  store i8 %41, ptr %43, align 1, !tbaa !17
  br label %9, !llvm.loop !30

44:                                               ; preds = %9, %9
  %45 = icmp eq i32 %14, 10
  %46 = icmp ne i32 %11, 0
  %47 = select i1 %45, i1 %46, i1 false
  br i1 %47, label %48, label %55

48:                                               ; preds = %44
  %49 = getelementptr i8, ptr %10, i32 %11
  %50 = getelementptr i8, ptr %49, i32 -1
  %51 = load i8, ptr %50, align 1, !tbaa !17
  %52 = icmp eq i8 %51, 13
  %53 = sext i1 %52 to i32
  %54 = add i32 %11, %53
  br label %55

55:                                               ; preds = %48, %44
  %56 = phi i32 [ %11, %44 ], [ %54, %48 ]
  %57 = tail call i64 @lepus_string_new(ptr noundef %10, i32 noundef %56) #9
  tail call void @free(ptr noundef %10) #7
  ret i64 %57
}

declare dso_local i32 @fgetc(ptr noundef) local_unnamed_addr #2

declare dso_local ptr @realloc(ptr noundef, i32 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local i64 @lepus_string_fixed(double noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = alloca [256 x i8], align 1
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  %4 = icmp slt i64 %1, 0
  %5 = trunc i64 %1 to i32
  %6 = select i1 %4, i32 3, i32 %5
  %7 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %3, i32 noundef 256, ptr noundef nonnull @.str.22, i32 noundef %6, double noundef %0) #7
  %8 = icmp slt i32 %7, 0
  br i1 %8, label %9, label %14

9:                                                ; preds = %2
  call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.23) #7
  %10 = load ptr, ptr @stdout, align 4, !tbaa !10
  %11 = call i32 @fflush(ptr noundef %10) #7
  %12 = load ptr, ptr @stderr, align 4, !tbaa !10
  %13 = call i32 (ptr, ptr, ...) @fprintf(ptr noundef %12, ptr noundef nonnull @.str, ptr noundef nonnull @.str.23) #7
  call void @lepus_host_trace() #7
  call void @exit(i32 noundef 1) #7
  br label %14

14:                                               ; preds = %9, %2
  %15 = call i32 @llvm.umin.i32(i32 %7, i32 255)
  %16 = call i64 @lepus_string_new(ptr noundef nonnull %3, i32 noundef %15) #9
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  ret i64 %16
}

; Function Attrs: nounwind
define dso_local i64 @lepus_read_number(i32 noundef %0) local_unnamed_addr #1 {
  %2 = alloca [256 x i8], align 1
  %3 = alloca double, align 8
  %4 = alloca i64, align 8
  %5 = alloca double, align 8
  %6 = alloca i64, align 8
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  %7 = load ptr, ptr @stdin, align 4, !tbaa !10
  %8 = call ptr @fgets(ptr noundef nonnull %2, i32 noundef 256, ptr noundef %7) #7
  %9 = icmp eq ptr %8, null
  br i1 %9, label %26, label %10

10:                                               ; preds = %1
  %11 = icmp eq i32 %0, 0
  br i1 %11, label %20, label %12

12:                                               ; preds = %10
  call void @llvm.lifetime.start.p0(ptr nonnull %3) #8
  store double 0.000000e+00, ptr %3, align 8, !tbaa !15
  %13 = call i32 (ptr, ptr, ...) @sscanf(ptr noundef nonnull %2, ptr noundef nonnull @.str.24, ptr noundef nonnull %3) #7
  %14 = icmp eq i32 %13, 1
  br i1 %14, label %16, label %15

15:                                               ; preds = %12
  store double 0.000000e+00, ptr %3, align 8, !tbaa !15
  br label %16

16:                                               ; preds = %15, %12
  call void @llvm.lifetime.start.p0(ptr nonnull %4) #8
  store i64 0, ptr %4, align 8, !tbaa !13
  call void @llvm.lifetime.start.p0(ptr nonnull %5) #8
  %17 = load double, ptr %3, align 8, !tbaa !15
  store double %17, ptr %5, align 8, !tbaa !15
  %18 = call ptr @memcpy(ptr noundef nonnull %4, ptr noundef nonnull %5, i32 noundef 8) #7
  %19 = load i64, ptr %4, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %5) #8
  call void @llvm.lifetime.end.p0(ptr nonnull %4) #8
  call void @llvm.lifetime.end.p0(ptr nonnull %3) #8
  br label %26

20:                                               ; preds = %10
  call void @llvm.lifetime.start.p0(ptr nonnull %6) #8
  store i64 0, ptr %6, align 8, !tbaa !13
  %21 = call i32 (ptr, ptr, ...) @sscanf(ptr noundef nonnull %2, ptr noundef nonnull @.str.25, ptr noundef nonnull %6) #7
  %22 = icmp eq i32 %21, 1
  br i1 %22, label %24, label %23

23:                                               ; preds = %20
  store i64 0, ptr %6, align 8, !tbaa !13
  br label %24

24:                                               ; preds = %23, %20
  %25 = load i64, ptr %6, align 8, !tbaa !13
  call void @llvm.lifetime.end.p0(ptr nonnull %6) #8
  br label %26

26:                                               ; preds = %1, %24, %16
  %27 = phi i64 [ %25, %24 ], [ %19, %16 ], [ 0, %1 ]
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret i64 %27
}

declare dso_local ptr @fgets(ptr noundef, i32 noundef, ptr noundef) local_unnamed_addr #2

declare dso_local i32 @sscanf(ptr noundef, ptr noundef, ...) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local range(i64 0, 2) i64 @lepus_stdin_eof() local_unnamed_addr #1 {
  %1 = load ptr, ptr @stdin, align 4, !tbaa !10
  %2 = tail call i32 @feof(ptr noundef %1) #7
  %3 = icmp ne i32 %2, 0
  %4 = zext i1 %3 to i64
  ret i64 %4
}

declare dso_local i32 @feof(ptr noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local i64 @lepus_string_of_int(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca [32 x i8], align 1
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  %3 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %2, i32 noundef 32, ptr noundef nonnull @.str.25, i64 noundef %0) #7
  %4 = call i32 @strlen(ptr noundef nonnull %2) #7
  %5 = call i64 @lepus_string_new(ptr noundef nonnull %2, i32 noundef %4) #9
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret i64 %5
}

; Function Attrs: nounwind
define dso_local i64 @lepus_string_of_double(double noundef %0) local_unnamed_addr #1 {
  %2 = alloca [64 x i8], align 1
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  %3 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %2, i32 noundef 64, ptr noundef nonnull @.str.26, double noundef %0) #7
  %4 = call i32 @strlen(ptr noundef nonnull %2) #7
  %5 = call i64 @lepus_string_new(ptr noundef nonnull %2, i32 noundef %4) #9
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  ret i64 %5
}

; Function Attrs: nounwind
define dso_local void @lepus_check(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  tail call void @lepus_bounds(i64 noundef %0, i64 noundef %1, ptr noundef nonnull @.str.27) #9
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_check_pointer(i64 noundef %0) local_unnamed_addr #1 {
  %2 = alloca [128 x i8], align 1
  %3 = icmp eq i64 %0, 0
  br i1 %3, label %4, label %10

4:                                                ; preds = %1
  call void @llvm.lifetime.start.p0(ptr nonnull %2) #8
  %5 = call i32 (ptr, i32, ptr, ...) @snprintf(ptr noundef nonnull %2, i32 noundef 128, ptr noundef nonnull @.str.8, ptr noundef nonnull @.str.28) #7
  call void @lepus_host_raise_callback_error(ptr noundef nonnull %2) #7
  %6 = load ptr, ptr @stdout, align 4, !tbaa !10
  %7 = call i32 @fflush(ptr noundef %6) #7
  %8 = load ptr, ptr @stderr, align 4, !tbaa !10
  %9 = call i32 (ptr, ptr, ...) @fprintf(ptr noundef %8, ptr noundef nonnull @.str, ptr noundef nonnull %2) #7
  call void @lepus_host_trace() #7
  call void @exit(i32 noundef 1) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %2) #8
  br label %10

10:                                               ; preds = %1, %4
  ret void
}

; Function Attrs: nounwind
define dso_local noundef i64 @lepus_require_reference(i64 noundef returned %0) local_unnamed_addr #1 {
  %2 = icmp eq i64 %0, 0
  br i1 %2, label %3, label %8

3:                                                ; preds = %1
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.29) #7
  %4 = load ptr, ptr @stdout, align 4, !tbaa !10
  %5 = tail call i32 @fflush(ptr noundef %4) #7
  %6 = load ptr, ptr @stderr, align 4, !tbaa !10
  %7 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %6, ptr noundef nonnull @.str, ptr noundef nonnull @.str.29) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  br label %8

8:                                                ; preds = %3, %1
  ret i64 %0
}

; Function Attrs: nounwind
define dso_local void @lepus_put_char(i64 noundef %0) local_unnamed_addr #1 {
  %2 = trunc i64 %0 to i32
  %3 = and i32 %2, 255
  %4 = load ptr, ptr @stdout, align 4, !tbaa !10
  %5 = tail call i32 @fputc(i32 noundef %3, ptr noundef %4) #7
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_abort(i64 noundef %0) local_unnamed_addr #1 {
  %2 = icmp eq i64 %0, 0
  br i1 %2, label %23, label %3

3:                                                ; preds = %1
  store i64 %0, ptr @lepus_fmt_at, align 8, !tbaa !13
  store i32 0, ptr @lepus_fmt_pos, align 4, !tbaa !18
  %4 = tail call ptr @lepus_string_bytes(i64 noundef %0) #9
  %5 = load i32, ptr @lepus_fmt_pos, align 4, !tbaa !18
  br label %6

6:                                                ; preds = %14, %3
  %7 = phi i32 [ %5, %3 ], [ %19, %14 ]
  %8 = getelementptr inbounds nuw i8, ptr %4, i32 %7
  %9 = load i8, ptr %8, align 1, !tbaa !17
  switch i8 %9, label %20 [
    i8 0, label %22
    i8 37, label %10
  ]

10:                                               ; preds = %6
  %11 = getelementptr i8, ptr %8, i32 1
  %12 = load i8, ptr %11, align 1, !tbaa !17
  %13 = icmp eq i8 %12, 37
  br i1 %13, label %14, label %20

14:                                               ; preds = %10, %20
  %15 = phi i32 [ %21, %20 ], [ 37, %10 ]
  %16 = phi i32 [ 1, %20 ], [ 2, %10 ]
  %17 = load ptr, ptr @stdout, align 4, !tbaa !10
  %18 = tail call i32 @fputc(i32 noundef %15, ptr noundef %17) #7
  %19 = add i32 %7, %16
  br label %6, !llvm.loop !28

20:                                               ; preds = %10, %6
  %21 = zext i8 %9 to i32
  br label %14

22:                                               ; preds = %6
  store i32 %7, ptr @lepus_fmt_pos, align 4, !tbaa !18
  br label %23

23:                                               ; preds = %22, %1
  tail call void @lepus_host_raise_callback_error(ptr noundef nonnull @.str.30) #7
  %24 = load ptr, ptr @stdout, align 4, !tbaa !10
  %25 = tail call i32 @fflush(ptr noundef %24) #7
  %26 = load ptr, ptr @stderr, align 4, !tbaa !10
  %27 = tail call i32 (ptr, ptr, ...) @fprintf(ptr noundef %26, ptr noundef nonnull @.str, ptr noundef nonnull @.str.30) #7
  tail call void @lepus_host_trace() #7
  tail call void @exit(i32 noundef 1) #7
  ret void
}

; Function Attrs: nounwind
define dso_local void @lepus_assert(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = icmp eq i64 %0, 0
  br i1 %3, label %4, label %5

4:                                                ; preds = %2
  tail call void @lepus_abort(i64 noundef %1) #9
  br label %5

5:                                                ; preds = %4, %2
  ret void
}

; Function Attrs: nounwind
define dso_local noundef i64 @lepus_copy_bytes(i64 noundef returned %0, i64 noundef %1, i64 noundef %2) local_unnamed_addr #1 {
  %4 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef %2) #7
  %5 = tail call ptr @lepus_host_address(i64 noundef %1, i64 noundef %2) #7
  %6 = trunc i64 %2 to i32
  %7 = tail call ptr @memmove(ptr noundef %4, ptr noundef %5, i32 noundef %6) #7
  ret i64 %0
}

declare dso_local ptr @memmove(ptr noundef, ptr noundef, i32 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local noundef i64 @lepus_set_bytes(i64 noundef returned %0, i64 noundef %1, i64 noundef %2) local_unnamed_addr #1 {
  %4 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef %2) #7
  %5 = trunc i64 %1 to i32
  %6 = trunc i64 %2 to i32
  %7 = tail call ptr @memset(ptr noundef %4, i32 noundef %5, i32 noundef %6) #7
  ret i64 %0
}

declare dso_local ptr @memset(ptr noundef, i32 noundef, i32 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local range(i64 0, 256) i64 @lepus_string_at(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = tail call ptr @lepus_string_bytes(i64 noundef %0) #9
  %4 = trunc i64 %1 to i32
  %5 = getelementptr inbounds i8, ptr %3, i32 %4
  %6 = load i8, ptr %5, align 1, !tbaa !17
  %7 = zext i8 %6 to i64
  ret i64 %7
}

; Function Attrs: nounwind
define dso_local void @lepus_string_set(i64 noundef %0, i64 noundef %1, i64 noundef %2) local_unnamed_addr #1 {
  %4 = add nsw i64 %0, 8
  %5 = add nsw i64 %4, %1
  %6 = trunc i64 %2 to i8
  %7 = tail call ptr @lepus_host_address(i64 noundef %5, i64 noundef 1) #7
  store i8 %6, ptr %7, align 1, !tbaa !17
  ret void
}

; Function Attrs: nounwind
define dso_local noundef i64 @lepus_string_concat(i64 noundef %0, i64 noundef %1) local_unnamed_addr #1 {
  %3 = alloca i64, align 8
  %4 = tail call i64 @lepus_string_length(i64 noundef %0) #9
  %5 = trunc i64 %4 to i32
  %6 = tail call i64 @lepus_string_length(i64 noundef %1) #9
  %7 = trunc i64 %6 to i32
  %8 = add i32 %7, %5
  %9 = add i32 %8, 8
  %10 = zext i32 %9 to i64
  %11 = tail call i64 @lepus_host_allocate(i64 noundef %10) #7
  %12 = zext i32 %8 to i64
  call void @llvm.lifetime.start.p0(ptr nonnull %3)
  store i64 %12, ptr %3, align 8, !tbaa !13
  %13 = tail call ptr @lepus_host_address(i64 noundef %11, i64 noundef 8) #7
  %14 = call ptr @memcpy(ptr noundef %13, ptr noundef nonnull %3, i32 noundef 8) #7
  call void @llvm.lifetime.end.p0(ptr nonnull %3)
  %15 = add nsw i64 %11, 8
  %16 = and i64 %4, 4294967295
  %17 = call ptr @lepus_host_address(i64 noundef %15, i64 noundef %16) #7
  %18 = call ptr @lepus_string_bytes(i64 noundef %0) #9
  %19 = call ptr @memcpy(ptr noundef %17, ptr noundef %18, i32 noundef %5) #7
  %20 = add nsw i64 %15, %16
  %21 = and i64 %6, 4294967295
  %22 = call ptr @lepus_host_address(i64 noundef %20, i64 noundef %21) #7
  %23 = call ptr @lepus_string_bytes(i64 noundef %1) #9
  %24 = call ptr @memcpy(ptr noundef %22, ptr noundef %23, i32 noundef %7) #7
  ret i64 %11
}

; Function Attrs: nounwind
define dso_local void @lepus_owned_drop(i64 noundef %0) local_unnamed_addr #1 {
  tail call void @lepus_host_drop(i64 noundef %0) #7
  ret void
}

; Function Attrs: nounwind
define dso_local i64 @lepus_function_target(i64 noundef %0) local_unnamed_addr #1 {
  %2 = tail call i64 @lepus_host_function(i64 noundef %0, i32 noundef 0) #7
  ret i64 %2
}

declare dso_local i64 @lepus_host_function(i64 noundef, i32 noundef) local_unnamed_addr #2

; Function Attrs: nounwind
define dso_local i64 @lepus_function_environment(i64 noundef %0) local_unnamed_addr #1 {
  %2 = tail call i64 @lepus_host_function(i64 noundef %0, i32 noundef 1) #7
  ret i64 %2
}

; Function Attrs: nounwind
define dso_local range(i64 0, 2) i64 @lepus_function_match(i64 noundef %0, ptr noundef %1) local_unnamed_addr #1 {
  %3 = icmp slt i64 %0, 1
  br i1 %3, label %20, label %4

4:                                                ; preds = %2
  %5 = and i64 %0, 4294967295
  %6 = load i64, ptr @lepus_data_size, align 8, !tbaa !13
  %7 = icmp ult i64 %5, %6
  br i1 %7, label %8, label %20

8:                                                ; preds = %4
  %9 = tail call i32 @strlen(ptr noundef %1) #7
  %10 = zext i32 %9 to i64
  %11 = sub nuw i64 %6, %5
  %12 = icmp ugt i64 %11, %10
  br i1 %12, label %13, label %20

13:                                               ; preds = %8
  %14 = add i32 %9, 1
  %15 = zext i32 %14 to i64
  %16 = tail call ptr @lepus_host_address(i64 noundef %0, i64 noundef %15) #7
  %17 = tail call i32 @memcmp(ptr noundef %16, ptr noundef %1, i32 noundef %14) #7
  %18 = icmp eq i32 %17, 0
  %19 = zext i1 %18 to i64
  br label %20

20:                                               ; preds = %13, %8, %2, %4
  %21 = phi i64 [ 0, %2 ], [ 0, %4 ], [ %19, %13 ], [ 0, %8 ]
  ret i64 %21
}

; Function Attrs: nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none)
declare i32 @llvm.umax.i32(i32, i32) #6

; Function Attrs: nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none)
declare i64 @llvm.smax.i64(i64, i64) #6

; Function Attrs: nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none)
declare i32 @llvm.umin.i32(i32, i32) #6

; Function Attrs: nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none)
declare range(i32 -1, 2) i32 @llvm.ucmp.i32.i32(i32, i32) #6

; Function Attrs: nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none)
declare i64 @llvm.smin.i64(i64, i64) #6

attributes #0 = { mustprogress nofree norecurse nosync nounwind willreturn memory(read, argmem: none, inaccessiblemem: none, target_mem: none) "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="generic-rv32" "target-features"="+32bit,+a,+c,+i,+m,+relax,+zaamo,+zalrsc,+zca,+zmmul,-b,-d,-e,-experimental-p,-experimental-smpmpmt,-experimental-svukte,-experimental-xqccmt,-experimental-xsfmclic,-experimental-xsfsclic,-experimental-y,-experimental-zibi,-experimental-zicfilp,-experimental-zicfiss,-experimental-zvabd,-experimental-zvbc32e,-experimental-zvdot4a8i,-experimental-zvfbdota32f,-experimental-zvfbfa,-experimental-zvfofp8min,-experimental-zvfqwbdota8f,-experimental-zvfqwdota8f,-experimental-zvfwbdota16bf,-experimental-zvfwdota16bf,-experimental-zvkgs,-experimental-zvqwbdota16i,-experimental-zvqwbdota8i,-experimental-zvqwdota16i,-experimental-zvqwdota8i,-experimental-zvvfmm,-experimental-zvvmm,-experimental-zvvmtls,-experimental-zvvmttls,-experimental-zvzip,-f,-h,-q,-sdext,-sdtrig,-sha,-shcounterenw,-shgatpa,-shlcofideleg,-shtvala,-shvsatpa,-shvstvala,-shvstvecd,-smaia,-smcdeleg,-smcntrpmf,-smcsrind,-smctr,-smdbltrp,-smepmp,-smmpm,-smnpm,-smrnmi,-smstateen,-ssaia,-ssccfg,-ssccptr,-sscofpmf,-sscounterenw,-sscsrind,-ssctr,-ssdbltrp,-ssnpm,-sspm,-ssqosid,-ssstateen,-ssstrict,-sstc,-sstvala,-sstvecd,-ssu64xl,-supm,-svade,-svadu,-svbare,-svinval,-svnapot,-svpbmt,-svrsw60t59b,-svvptc,-v,-xaifet,-xandesbfhcvt,-xandesperf,-xandesvbfhcvt,-xandesvdot,-xandesvpackfph,-xandesvsinth,-xandesvsintload,-xcheriot,-xcvalu,-xcvbi,-xcvbitmanip,-xcvelw,-xcvmac,-xcvmem,-xcvsimd,-xmipscbop,-xmipscmov,-xmipsexectl,-xmipslsp,-xqccmp,-xqci,-xqcia,-xqciac,-xqcibi,-xqcibm,-xqcicli,-xqcicm,-xqcics,-xqcicsr,-xqciint,-xqciio,-xqcilb,-xqcili,-xqcilia,-xqcilo,-xqcilsm,-xqcisim,-xqcisls,-xqcisync,-xsfcease,-xsfmm128t,-xsfmm16t,-xsfmm32a,-xsfmm32a16f,-xsfmm32a32f,-xsfmm32a8f,-xsfmm32a8i,-xsfmm32t,-xsfmm64a64f,-xsfmm64t,-xsfmmbase,-xsfvcp,-xsfvfbfexp16e,-xsfvfexp16e,-xsfvfexp32e,-xsfvfexpa,-xsfvfexpa64e,-xsfvfnrclipxfqf,-xsfvfwmaccqqq,-xsfvqmaccdod,-xsfvqmaccqoq,-xsifivecdiscarddlone,-xsifivecflushdlone,-xsmtvdot,-xsmtvdotii,-xtheadba,-xtheadbb,-xtheadbs,-xtheadcmo,-xtheadcondmov,-xtheadfmemidx,-xtheadmac,-xtheadmemidx,-xtheadmempair,-xtheadsync,-xtheadvdot,-xventanacondops,-xwchc,-za128rs,-za64rs,-zabha,-zacas,-zalasr,-zama16b,-zawrs,-zba,-zbb,-zbc,-zbkb,-zbkc,-zbkx,-zbs,-zcb,-zcd,-zce,-zcf,-zclsd,-zcmop,-zcmp,-zcmt,-zdinx,-zfa,-zfbfmin,-zfh,-zfhmin,-zfinx,-zhinx,-zhinxmin,-zic64b,-zicbom,-zicbop,-zicboz,-ziccamoa,-ziccamoc,-ziccid,-ziccif,-zicclsm,-ziccrse,-zicntr,-zicond,-zicsr,-zifencei,-zihintntl,-zihintpause,-zihpm,-zilsd,-zimop,-zk,-zkn,-zknd,-zkne,-zknh,-zkr,-zks,-zksed,-zksh,-zkt,-ztso,-zvbb,-zvbc,-zve32f,-zve32x,-zve64d,-zve64f,-zve64x,-zvfbfmin,-zvfbfwma,-zvfh,-zvfhmin,-zvkb,-zvkg,-zvkn,-zvknc,-zvkned,-zvkng,-zvknha,-zvknhb,-zvks,-zvksc,-zvksed,-zvksg,-zvksh,-zvkt,-zvl1024b,-zvl128b,-zvl16384b,-zvl2048b,-zvl256b,-zvl32768b,-zvl32b,-zvl4096b,-zvl512b,-zvl64b,-zvl65536b,-zvl8192b" }
attributes #1 = { nounwind "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="generic-rv32" "target-features"="+32bit,+a,+c,+i,+m,+relax,+zaamo,+zalrsc,+zca,+zmmul,-b,-d,-e,-experimental-p,-experimental-smpmpmt,-experimental-svukte,-experimental-xqccmt,-experimental-xsfmclic,-experimental-xsfsclic,-experimental-y,-experimental-zibi,-experimental-zicfilp,-experimental-zicfiss,-experimental-zvabd,-experimental-zvbc32e,-experimental-zvdot4a8i,-experimental-zvfbdota32f,-experimental-zvfbfa,-experimental-zvfofp8min,-experimental-zvfqwbdota8f,-experimental-zvfqwdota8f,-experimental-zvfwbdota16bf,-experimental-zvfwdota16bf,-experimental-zvkgs,-experimental-zvqwbdota16i,-experimental-zvqwbdota8i,-experimental-zvqwdota16i,-experimental-zvqwdota8i,-experimental-zvvfmm,-experimental-zvvmm,-experimental-zvvmtls,-experimental-zvvmttls,-experimental-zvzip,-f,-h,-q,-sdext,-sdtrig,-sha,-shcounterenw,-shgatpa,-shlcofideleg,-shtvala,-shvsatpa,-shvstvala,-shvstvecd,-smaia,-smcdeleg,-smcntrpmf,-smcsrind,-smctr,-smdbltrp,-smepmp,-smmpm,-smnpm,-smrnmi,-smstateen,-ssaia,-ssccfg,-ssccptr,-sscofpmf,-sscounterenw,-sscsrind,-ssctr,-ssdbltrp,-ssnpm,-sspm,-ssqosid,-ssstateen,-ssstrict,-sstc,-sstvala,-sstvecd,-ssu64xl,-supm,-svade,-svadu,-svbare,-svinval,-svnapot,-svpbmt,-svrsw60t59b,-svvptc,-v,-xaifet,-xandesbfhcvt,-xandesperf,-xandesvbfhcvt,-xandesvdot,-xandesvpackfph,-xandesvsinth,-xandesvsintload,-xcheriot,-xcvalu,-xcvbi,-xcvbitmanip,-xcvelw,-xcvmac,-xcvmem,-xcvsimd,-xmipscbop,-xmipscmov,-xmipsexectl,-xmipslsp,-xqccmp,-xqci,-xqcia,-xqciac,-xqcibi,-xqcibm,-xqcicli,-xqcicm,-xqcics,-xqcicsr,-xqciint,-xqciio,-xqcilb,-xqcili,-xqcilia,-xqcilo,-xqcilsm,-xqcisim,-xqcisls,-xqcisync,-xsfcease,-xsfmm128t,-xsfmm16t,-xsfmm32a,-xsfmm32a16f,-xsfmm32a32f,-xsfmm32a8f,-xsfmm32a8i,-xsfmm32t,-xsfmm64a64f,-xsfmm64t,-xsfmmbase,-xsfvcp,-xsfvfbfexp16e,-xsfvfexp16e,-xsfvfexp32e,-xsfvfexpa,-xsfvfexpa64e,-xsfvfnrclipxfqf,-xsfvfwmaccqqq,-xsfvqmaccdod,-xsfvqmaccqoq,-xsifivecdiscarddlone,-xsifivecflushdlone,-xsmtvdot,-xsmtvdotii,-xtheadba,-xtheadbb,-xtheadbs,-xtheadcmo,-xtheadcondmov,-xtheadfmemidx,-xtheadmac,-xtheadmemidx,-xtheadmempair,-xtheadsync,-xtheadvdot,-xventanacondops,-xwchc,-za128rs,-za64rs,-zabha,-zacas,-zalasr,-zama16b,-zawrs,-zba,-zbb,-zbc,-zbkb,-zbkc,-zbkx,-zbs,-zcb,-zcd,-zce,-zcf,-zclsd,-zcmop,-zcmp,-zcmt,-zdinx,-zfa,-zfbfmin,-zfh,-zfhmin,-zfinx,-zhinx,-zhinxmin,-zic64b,-zicbom,-zicbop,-zicboz,-ziccamoa,-ziccamoc,-ziccid,-ziccif,-zicclsm,-ziccrse,-zicntr,-zicond,-zicsr,-zifencei,-zihintntl,-zihintpause,-zihpm,-zilsd,-zimop,-zk,-zkn,-zknd,-zkne,-zknh,-zkr,-zks,-zksed,-zksh,-zkt,-ztso,-zvbb,-zvbc,-zve32f,-zve32x,-zve64d,-zve64f,-zve64x,-zvfbfmin,-zvfbfwma,-zvfh,-zvfhmin,-zvkb,-zvkg,-zvkn,-zvknc,-zvkned,-zvkng,-zvknha,-zvknhb,-zvks,-zvksc,-zvksed,-zvksg,-zvksh,-zvkt,-zvl1024b,-zvl128b,-zvl16384b,-zvl2048b,-zvl256b,-zvl32768b,-zvl32b,-zvl4096b,-zvl512b,-zvl64b,-zvl65536b,-zvl8192b" }
attributes #2 = { "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="generic-rv32" "target-features"="+32bit,+a,+c,+i,+m,+relax,+zaamo,+zalrsc,+zca,+zmmul,-b,-d,-e,-experimental-p,-experimental-smpmpmt,-experimental-svukte,-experimental-xqccmt,-experimental-xsfmclic,-experimental-xsfsclic,-experimental-y,-experimental-zibi,-experimental-zicfilp,-experimental-zicfiss,-experimental-zvabd,-experimental-zvbc32e,-experimental-zvdot4a8i,-experimental-zvfbdota32f,-experimental-zvfbfa,-experimental-zvfofp8min,-experimental-zvfqwbdota8f,-experimental-zvfqwdota8f,-experimental-zvfwbdota16bf,-experimental-zvfwdota16bf,-experimental-zvkgs,-experimental-zvqwbdota16i,-experimental-zvqwbdota8i,-experimental-zvqwdota16i,-experimental-zvqwdota8i,-experimental-zvvfmm,-experimental-zvvmm,-experimental-zvvmtls,-experimental-zvvmttls,-experimental-zvzip,-f,-h,-q,-sdext,-sdtrig,-sha,-shcounterenw,-shgatpa,-shlcofideleg,-shtvala,-shvsatpa,-shvstvala,-shvstvecd,-smaia,-smcdeleg,-smcntrpmf,-smcsrind,-smctr,-smdbltrp,-smepmp,-smmpm,-smnpm,-smrnmi,-smstateen,-ssaia,-ssccfg,-ssccptr,-sscofpmf,-sscounterenw,-sscsrind,-ssctr,-ssdbltrp,-ssnpm,-sspm,-ssqosid,-ssstateen,-ssstrict,-sstc,-sstvala,-sstvecd,-ssu64xl,-supm,-svade,-svadu,-svbare,-svinval,-svnapot,-svpbmt,-svrsw60t59b,-svvptc,-v,-xaifet,-xandesbfhcvt,-xandesperf,-xandesvbfhcvt,-xandesvdot,-xandesvpackfph,-xandesvsinth,-xandesvsintload,-xcheriot,-xcvalu,-xcvbi,-xcvbitmanip,-xcvelw,-xcvmac,-xcvmem,-xcvsimd,-xmipscbop,-xmipscmov,-xmipsexectl,-xmipslsp,-xqccmp,-xqci,-xqcia,-xqciac,-xqcibi,-xqcibm,-xqcicli,-xqcicm,-xqcics,-xqcicsr,-xqciint,-xqciio,-xqcilb,-xqcili,-xqcilia,-xqcilo,-xqcilsm,-xqcisim,-xqcisls,-xqcisync,-xsfcease,-xsfmm128t,-xsfmm16t,-xsfmm32a,-xsfmm32a16f,-xsfmm32a32f,-xsfmm32a8f,-xsfmm32a8i,-xsfmm32t,-xsfmm64a64f,-xsfmm64t,-xsfmmbase,-xsfvcp,-xsfvfbfexp16e,-xsfvfexp16e,-xsfvfexp32e,-xsfvfexpa,-xsfvfexpa64e,-xsfvfnrclipxfqf,-xsfvfwmaccqqq,-xsfvqmaccdod,-xsfvqmaccqoq,-xsifivecdiscarddlone,-xsifivecflushdlone,-xsmtvdot,-xsmtvdotii,-xtheadba,-xtheadbb,-xtheadbs,-xtheadcmo,-xtheadcondmov,-xtheadfmemidx,-xtheadmac,-xtheadmemidx,-xtheadmempair,-xtheadsync,-xtheadvdot,-xventanacondops,-xwchc,-za128rs,-za64rs,-zabha,-zacas,-zalasr,-zama16b,-zawrs,-zba,-zbb,-zbc,-zbkb,-zbkc,-zbkx,-zbs,-zcb,-zcd,-zce,-zcf,-zclsd,-zcmop,-zcmp,-zcmt,-zdinx,-zfa,-zfbfmin,-zfh,-zfhmin,-zfinx,-zhinx,-zhinxmin,-zic64b,-zicbom,-zicbop,-zicboz,-ziccamoa,-ziccamoc,-ziccid,-ziccif,-zicclsm,-ziccrse,-zicntr,-zicond,-zicsr,-zifencei,-zihintntl,-zihintpause,-zihpm,-zilsd,-zimop,-zk,-zkn,-zknd,-zkne,-zknh,-zkr,-zks,-zksed,-zksh,-zkt,-ztso,-zvbb,-zvbc,-zve32f,-zve32x,-zve64d,-zve64f,-zve64x,-zvfbfmin,-zvfbfwma,-zvfh,-zvfhmin,-zvkb,-zvkg,-zvkn,-zvknc,-zvkned,-zvkng,-zvknha,-zvknhb,-zvks,-zvksc,-zvksed,-zvksg,-zvksh,-zvkt,-zvl1024b,-zvl128b,-zvl16384b,-zvl2048b,-zvl256b,-zvl32768b,-zvl32b,-zvl4096b,-zvl512b,-zvl64b,-zvl65536b,-zvl8192b" }
attributes #3 = { mustprogress nocallback nofree nosync nounwind willreturn memory(argmem: readwrite) }
attributes #4 = { mustprogress nofree norecurse nosync nounwind willreturn memory(none) "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="generic-rv32" "target-features"="+32bit,+a,+c,+i,+m,+relax,+zaamo,+zalrsc,+zca,+zmmul,-b,-d,-e,-experimental-p,-experimental-smpmpmt,-experimental-svukte,-experimental-xqccmt,-experimental-xsfmclic,-experimental-xsfsclic,-experimental-y,-experimental-zibi,-experimental-zicfilp,-experimental-zicfiss,-experimental-zvabd,-experimental-zvbc32e,-experimental-zvdot4a8i,-experimental-zvfbdota32f,-experimental-zvfbfa,-experimental-zvfofp8min,-experimental-zvfqwbdota8f,-experimental-zvfqwdota8f,-experimental-zvfwbdota16bf,-experimental-zvfwdota16bf,-experimental-zvkgs,-experimental-zvqwbdota16i,-experimental-zvqwbdota8i,-experimental-zvqwdota16i,-experimental-zvqwdota8i,-experimental-zvvfmm,-experimental-zvvmm,-experimental-zvvmtls,-experimental-zvvmttls,-experimental-zvzip,-f,-h,-q,-sdext,-sdtrig,-sha,-shcounterenw,-shgatpa,-shlcofideleg,-shtvala,-shvsatpa,-shvstvala,-shvstvecd,-smaia,-smcdeleg,-smcntrpmf,-smcsrind,-smctr,-smdbltrp,-smepmp,-smmpm,-smnpm,-smrnmi,-smstateen,-ssaia,-ssccfg,-ssccptr,-sscofpmf,-sscounterenw,-sscsrind,-ssctr,-ssdbltrp,-ssnpm,-sspm,-ssqosid,-ssstateen,-ssstrict,-sstc,-sstvala,-sstvecd,-ssu64xl,-supm,-svade,-svadu,-svbare,-svinval,-svnapot,-svpbmt,-svrsw60t59b,-svvptc,-v,-xaifet,-xandesbfhcvt,-xandesperf,-xandesvbfhcvt,-xandesvdot,-xandesvpackfph,-xandesvsinth,-xandesvsintload,-xcheriot,-xcvalu,-xcvbi,-xcvbitmanip,-xcvelw,-xcvmac,-xcvmem,-xcvsimd,-xmipscbop,-xmipscmov,-xmipsexectl,-xmipslsp,-xqccmp,-xqci,-xqcia,-xqciac,-xqcibi,-xqcibm,-xqcicli,-xqcicm,-xqcics,-xqcicsr,-xqciint,-xqciio,-xqcilb,-xqcili,-xqcilia,-xqcilo,-xqcilsm,-xqcisim,-xqcisls,-xqcisync,-xsfcease,-xsfmm128t,-xsfmm16t,-xsfmm32a,-xsfmm32a16f,-xsfmm32a32f,-xsfmm32a8f,-xsfmm32a8i,-xsfmm32t,-xsfmm64a64f,-xsfmm64t,-xsfmmbase,-xsfvcp,-xsfvfbfexp16e,-xsfvfexp16e,-xsfvfexp32e,-xsfvfexpa,-xsfvfexpa64e,-xsfvfnrclipxfqf,-xsfvfwmaccqqq,-xsfvqmaccdod,-xsfvqmaccqoq,-xsifivecdiscarddlone,-xsifivecflushdlone,-xsmtvdot,-xsmtvdotii,-xtheadba,-xtheadbb,-xtheadbs,-xtheadcmo,-xtheadcondmov,-xtheadfmemidx,-xtheadmac,-xtheadmemidx,-xtheadmempair,-xtheadsync,-xtheadvdot,-xventanacondops,-xwchc,-za128rs,-za64rs,-zabha,-zacas,-zalasr,-zama16b,-zawrs,-zba,-zbb,-zbc,-zbkb,-zbkc,-zbkx,-zbs,-zcb,-zcd,-zce,-zcf,-zclsd,-zcmop,-zcmp,-zcmt,-zdinx,-zfa,-zfbfmin,-zfh,-zfhmin,-zfinx,-zhinx,-zhinxmin,-zic64b,-zicbom,-zicbop,-zicboz,-ziccamoa,-ziccamoc,-ziccid,-ziccif,-zicclsm,-ziccrse,-zicntr,-zicond,-zicsr,-zifencei,-zihintntl,-zihintpause,-zihpm,-zilsd,-zimop,-zk,-zkn,-zknd,-zkne,-zknh,-zkr,-zks,-zksed,-zksh,-zkt,-ztso,-zvbb,-zvbc,-zve32f,-zve32x,-zve64d,-zve64f,-zve64x,-zvfbfmin,-zvfbfwma,-zvfh,-zvfhmin,-zvkb,-zvkg,-zvkn,-zvknc,-zvkned,-zvkng,-zvknha,-zvknhb,-zvks,-zvksc,-zvksed,-zvksg,-zvksh,-zvkt,-zvl1024b,-zvl128b,-zvl16384b,-zvl2048b,-zvl256b,-zvl32768b,-zvl32b,-zvl4096b,-zvl512b,-zvl64b,-zvl65536b,-zvl8192b" }
attributes #5 = { mustprogress nofree norecurse nosync nounwind willreturn memory(write, argmem: none, inaccessiblemem: none, target_mem: none) "no-builtins" "no-trapping-math"="true" "stack-protector-buffer-size"="8" "target-cpu"="generic-rv32" "target-features"="+32bit,+a,+c,+i,+m,+relax,+zaamo,+zalrsc,+zca,+zmmul,-b,-d,-e,-experimental-p,-experimental-smpmpmt,-experimental-svukte,-experimental-xqccmt,-experimental-xsfmclic,-experimental-xsfsclic,-experimental-y,-experimental-zibi,-experimental-zicfilp,-experimental-zicfiss,-experimental-zvabd,-experimental-zvbc32e,-experimental-zvdot4a8i,-experimental-zvfbdota32f,-experimental-zvfbfa,-experimental-zvfofp8min,-experimental-zvfqwbdota8f,-experimental-zvfqwdota8f,-experimental-zvfwbdota16bf,-experimental-zvfwdota16bf,-experimental-zvkgs,-experimental-zvqwbdota16i,-experimental-zvqwbdota8i,-experimental-zvqwdota16i,-experimental-zvqwdota8i,-experimental-zvvfmm,-experimental-zvvmm,-experimental-zvvmtls,-experimental-zvvmttls,-experimental-zvzip,-f,-h,-q,-sdext,-sdtrig,-sha,-shcounterenw,-shgatpa,-shlcofideleg,-shtvala,-shvsatpa,-shvstvala,-shvstvecd,-smaia,-smcdeleg,-smcntrpmf,-smcsrind,-smctr,-smdbltrp,-smepmp,-smmpm,-smnpm,-smrnmi,-smstateen,-ssaia,-ssccfg,-ssccptr,-sscofpmf,-sscounterenw,-sscsrind,-ssctr,-ssdbltrp,-ssnpm,-sspm,-ssqosid,-ssstateen,-ssstrict,-sstc,-sstvala,-sstvecd,-ssu64xl,-supm,-svade,-svadu,-svbare,-svinval,-svnapot,-svpbmt,-svrsw60t59b,-svvptc,-v,-xaifet,-xandesbfhcvt,-xandesperf,-xandesvbfhcvt,-xandesvdot,-xandesvpackfph,-xandesvsinth,-xandesvsintload,-xcheriot,-xcvalu,-xcvbi,-xcvbitmanip,-xcvelw,-xcvmac,-xcvmem,-xcvsimd,-xmipscbop,-xmipscmov,-xmipsexectl,-xmipslsp,-xqccmp,-xqci,-xqcia,-xqciac,-xqcibi,-xqcibm,-xqcicli,-xqcicm,-xqcics,-xqcicsr,-xqciint,-xqciio,-xqcilb,-xqcili,-xqcilia,-xqcilo,-xqcilsm,-xqcisim,-xqcisls,-xqcisync,-xsfcease,-xsfmm128t,-xsfmm16t,-xsfmm32a,-xsfmm32a16f,-xsfmm32a32f,-xsfmm32a8f,-xsfmm32a8i,-xsfmm32t,-xsfmm64a64f,-xsfmm64t,-xsfmmbase,-xsfvcp,-xsfvfbfexp16e,-xsfvfexp16e,-xsfvfexp32e,-xsfvfexpa,-xsfvfexpa64e,-xsfvfnrclipxfqf,-xsfvfwmaccqqq,-xsfvqmaccdod,-xsfvqmaccqoq,-xsifivecdiscarddlone,-xsifivecflushdlone,-xsmtvdot,-xsmtvdotii,-xtheadba,-xtheadbb,-xtheadbs,-xtheadcmo,-xtheadcondmov,-xtheadfmemidx,-xtheadmac,-xtheadmemidx,-xtheadmempair,-xtheadsync,-xtheadvdot,-xventanacondops,-xwchc,-za128rs,-za64rs,-zabha,-zacas,-zalasr,-zama16b,-zawrs,-zba,-zbb,-zbc,-zbkb,-zbkc,-zbkx,-zbs,-zcb,-zcd,-zce,-zcf,-zclsd,-zcmop,-zcmp,-zcmt,-zdinx,-zfa,-zfbfmin,-zfh,-zfhmin,-zfinx,-zhinx,-zhinxmin,-zic64b,-zicbom,-zicbop,-zicboz,-ziccamoa,-ziccamoc,-ziccid,-ziccif,-zicclsm,-ziccrse,-zicntr,-zicond,-zicsr,-zifencei,-zihintntl,-zihintpause,-zihpm,-zilsd,-zimop,-zk,-zkn,-zknd,-zkne,-zknh,-zkr,-zks,-zksed,-zksh,-zkt,-ztso,-zvbb,-zvbc,-zve32f,-zve32x,-zve64d,-zve64f,-zve64x,-zvfbfmin,-zvfbfwma,-zvfh,-zvfhmin,-zvkb,-zvkg,-zvkn,-zvknc,-zvkned,-zvkng,-zvknha,-zvknhb,-zvks,-zvksc,-zvksed,-zvksg,-zvksh,-zvkt,-zvl1024b,-zvl128b,-zvl16384b,-zvl2048b,-zvl256b,-zvl32768b,-zvl32b,-zvl4096b,-zvl512b,-zvl64b,-zvl65536b,-zvl8192b" }
attributes #6 = { nocallback nocreateundeforpoison nofree nosync nounwind speculatable willreturn memory(none) }
attributes #7 = { nobuiltin nounwind "no-builtins" }
attributes #8 = { nounwind }
attributes #9 = { nobuiltin "no-builtins" }

!llvm.module.flags = !{!0, !1, !3}
!llvm.ident = !{!4}
!llvm.errno.tbaa = !{!5}

!0 = !{i32 1, !"target-abi", !"ilp32"}
!1 = !{i32 6, !"riscv-isa", !2}
!2 = !{!"rv32i2p1_m2p0_a2p1_c2p0_zmmul1p0_zaamo1p0_zalrsc1p0_zca1p0"}
!3 = !{i32 8, !"SmallDataLimit", i32 0}
!4 = !{!"clang version 23.1.4 (https://github.com/llvm/llvm-project.git 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)"}
!5 = !{!6, !7, i64 0}
!6 = !{!"__libc_errno", !7, i64 0}
!7 = !{!"int", !8, i64 0}
!8 = !{!"omnipotent char", !9, i64 0}
!9 = !{!"Simple C/C++ TBAA"}
!10 = !{!11, !11, i64 0}
!11 = !{!"p1 _ZTS9LepusFile", !12, i64 0}
!12 = !{!"any pointer", !8, i64 0}
!13 = !{!14, !14, i64 0}
!14 = !{!"long long", !8, i64 0}
!15 = !{!16, !16, i64 0}
!16 = !{!"double", !8, i64 0}
!17 = !{!8, !8, i64 0}
!18 = !{!7, !7, i64 0}
!19 = !{!20, !20, i64 0}
!20 = !{!"short", !8, i64 0}
!21 = distinct !{!21, !22, !23}
!22 = !{!"llvm.loop.mustprogress"}
!23 = !{!"llvm.loop.unroll.disable"}
!24 = distinct !{!24, !22, !23}
!25 = distinct !{!25, !22, !23}
!26 = distinct !{!26, !22, !23}
!27 = distinct !{!27, !22, !23}
!28 = distinct !{!28, !22, !23}
!29 = distinct !{!29, !22, !23}
!30 = distinct !{!30, !22, !23}
